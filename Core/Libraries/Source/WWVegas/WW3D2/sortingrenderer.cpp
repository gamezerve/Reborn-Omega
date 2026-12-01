/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : ww3d                                                         *
 *                                                                                             *
 *                     $Archive:: /Commando/Code/ww3d2/sortingrenderer.cpp                    $*
 *                                                                                             *
 *              Original Author:: Greg Hjelstrom                                               *
 *                                                                                             *
 *                       Author : Kenny Mitchell                                               *
 *                                                                                             *
 *                     $Modtime:: 06/27/02 1:27p                                              $*
 *                                                                                             *
 *                    $Revision:: 2                                                           $*
 *                                                                                             *
 * 06/26/02 KM Matrix name change to avoid MAX conflicts                                       *
 * 06/27/02 KM Changes to max texture stage caps																*
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "sortingrenderer.h"
#include "dx8vertexbuffer.h"
#include "dx8indexbuffer.h"
#include "dx8wrapper.h"
#include "Renderer.h"
#include "vertmaterial.h"
#include "texture.h"
#include "d3d8.h"
#include "statistics.h"
#include <WWDebug/wwprofile.h>
#include <Utility/cmath_adapter.h>
#include <algorithm>
#include <list>


bool SortingRendererClass::_EnableTriangleDraw=true;
static unsigned DEFAULT_SORTING_POLY_COUNT = 16384;	// (count * 3) must be less than 65536
static unsigned DEFAULT_SORTING_VERTEX_COUNT = 32768;	// count must be less than 65536

void SortingRendererClass::SetMinVertexBufferSize( unsigned val )
{
	DEFAULT_SORTING_VERTEX_COUNT = val;
	DEFAULT_SORTING_POLY_COUNT = val/2;	//typically have 2:1 vertex:triangle ratio.
}

struct ShortVectorIStruct
{
	unsigned short i;
	unsigned short j;
	unsigned short k;
};

struct TempIndexStruct
{
	ShortVectorIStruct tri;
	unsigned short idx;
	float z;
};

bool operator <(const TempIndexStruct &l, const TempIndexStruct &r) { return l.z < r.z; }
bool operator <=(const TempIndexStruct &l, const TempIndexStruct &r) { return l.z <= r.z; }
bool operator >(const TempIndexStruct &l, const TempIndexStruct &r) { return l.z > r.z; }
bool operator >=(const TempIndexStruct &l, const TempIndexStruct &r) { return l.z >= r.z; }
bool operator ==(const TempIndexStruct &l, const TempIndexStruct &r) { return l.z == r.z; }
// ----------------------------------------------------------------------------
static
void InsertionSort(TempIndexStruct *begin, TempIndexStruct *end)
{
	for (TempIndexStruct *iter = begin + 1; iter < end; ++iter) {
		TempIndexStruct val = iter[0];
		TempIndexStruct *insert = iter;
		while (insert != begin && insert[-1] > val) {
			insert[0] = insert[-1];
			insert -= 1;
		}
		insert[0] = val;
	}
}

// ----------------------------------------------------------------------------
static
void Sort(TempIndexStruct *begin, TempIndexStruct *end)
{
	const int diff = end - begin;
	if (diff <= 16) {
		// Insertion sort has less overhead for small arrays
		InsertionSort(begin, end);
	} else {
		// Choose the median of begin, mid, and (end - 1) as the partitioning element.
		// Rearrange so that *(begin + 1) <= *begin <= *(end - 1).  These will be guard
		// elements.
		TempIndexStruct *mid = begin + diff/2;
		std::swap(mid[0], begin[1]);
		if (begin[1] > end[-1]) {
			std::swap(begin[1], end[-1]);
		}
		if (begin[0] > end[-1]) {
			std::swap(begin[0], end[-1]);
		}
		if (begin[1] > begin[0]) {
			std::swap(begin[1], begin[0]);
		}

		// *begin is now the partitioning element
		TempIndexStruct *begin1 = begin + 1;	// TODO: Temp fix until I find out who is passing me NaN
		TempIndexStruct *end1 = end - 1;			// TODO: Temp fix until I find out who is passing me NaN
		TempIndexStruct *left = begin + 1;
		TempIndexStruct *right = end - 1;
		for (;;) {
#if 0		// TODO: Temp fix until I find out who is passing me NaN.
			do ++left; while (left[0] < begin[0]);		// Scan up to find element >= than partition
			do --right; while (right[0] > begin[0]);	// Scan down to find element <= than partition
#else
			do ++left; while (left < end1 && left[0] < begin[0]);		// Scan up to find element >= than partition
			do --right; while (right > begin1 && right[0] > begin[0]);	// Scan down to find element <= than partition
#endif
			if (right < left) break;									// Pointers crossed.  Partitioning completed.
			std::swap(left[0], right[0]);							// Exchange elements.
		}
		std::swap(begin[0], right[0]);							// Insert partition element

		// Sort the smaller subarray first then the larger
		if (right - begin > end - (right + 1)) {
			Sort(right + 1, end);
			Sort(begin, right);
		} else {
			Sort(begin, right);
			Sort(right + 1, end);
		}
	}
}

// ----------------------------------------------------------------------------

class SortingNodeStruct
{
	W3DMPO_CODE(SortingNodeStruct)

public:
	RenderStateStruct sorting_state;

	Vector3 transformed_center;
	unsigned short start_index;			// First index used in the ib
	unsigned short polygon_count;			// Polygon count to process (3 indices = one polygon)
	unsigned short min_vertex_index;		// First index used in the vb
	unsigned short vertex_count;			// Number of vertices used in vb
};

typedef std::list<SortingNodeStruct*> SortingNodeStructList;
static SortingNodeStructList sorted_list;
static SortingNodeStructList unsorted_list;
static SortingNodeStructList clean_list;
static unsigned total_sorting_vertices;

static SortingNodeStruct* Get_Sorting_Struct()
{
	if (!clean_list.empty()) {
		SortingNodeStruct* state = clean_list.front();
		clean_list.pop_front();
		return state;
	}
	return W3DNEW SortingNodeStruct();
}

// ----------------------------------------------------------------------------
//
// Temporary arrays for the sorting system
//
// ----------------------------------------------------------------------------

static TempIndexStruct* temp_index_array;
static unsigned temp_index_array_count;

static TempIndexStruct* Get_Temp_Index_Array(unsigned count)
{
	if (count < DEFAULT_SORTING_POLY_COUNT)
		count = DEFAULT_SORTING_POLY_COUNT;
	if (count>temp_index_array_count) {
		delete[] temp_index_array;
		temp_index_array=W3DNEWARRAY TempIndexStruct[count];
		temp_index_array_count=count;
	}
	return temp_index_array;
}

// ----------------------------------------------------------------------------
//
// Insert triangles to the sorting system.
//
// ----------------------------------------------------------------------------

void SortingRendererClass::Insert_Triangles(
	const SphereClass& bounding_sphere,
	unsigned short start_index,
	unsigned short polygon_count,
	unsigned short min_vertex_index,
	unsigned short vertex_count)
{
	if (!WW3D::Is_Sorting_Enabled()) {
		Renderer::Draw_Triangles(start_index,polygon_count,min_vertex_index,vertex_count);
		return;
	}

	SNAPSHOT_SAY(("SortingRenderer::Insert(start_i: %d, polygons : %d, min_vi: %d, vertex_count: %d)",
		start_index,polygon_count,min_vertex_index,vertex_count));


	DX8_RECORD_SORTING_RENDER(polygon_count,vertex_count);

	SortingNodeStruct* state=Get_Sorting_Struct();

	DX8Wrapper::Get_Render_State(state->sorting_state);

 	WWASSERT(
		((state->sorting_state.index_buffer_type==BUFFER_TYPE_SORTING || state->sorting_state.index_buffer_type==BUFFER_TYPE_DYNAMIC_SORTING) &&
		(state->sorting_state.vertex_buffer_types[0]==BUFFER_TYPE_SORTING || state->sorting_state.vertex_buffer_types[0]==BUFFER_TYPE_DYNAMIC_SORTING)));


	state->start_index=start_index;
	state->polygon_count=polygon_count;
	state->min_vertex_index=min_vertex_index;
	state->vertex_count=vertex_count;

	if (bounding_sphere.Is_Valid())
	{
		const Matrix4x4 mtx=To_Matrix4x4(state->sorting_state.view)*To_Matrix4x4(state->sorting_state.world);
		Matrix4x4::Transform_Vector(mtx,bounding_sphere.Center,&state->transformed_center);

		Insert_To_Sorted_List(state);
	}
	else
	{
		// TheSuperHackers @perf stephanmeesters 04/07/2026 Nodes without bounding information do not require sorting.
		state->transformed_center = Vector3(0.0f, 0.0f, 0.0f);
		unsorted_list.push_back(state);
	}

#ifdef DEBUG_CRASHING
	SortingVertexBufferClass* vertex_buffer=static_cast<SortingVertexBufferClass*>(state->sorting_state.vertex_buffers[0]);
	WWASSERT(vertex_buffer);
	WWASSERT(state->vertex_count<=vertex_buffer->Get_Vertex_Count());

	unsigned short* indices=nullptr;
	SortingIndexBufferClass* index_buffer=static_cast<SortingIndexBufferClass*>(state->sorting_state.index_buffer);
	WWASSERT(index_buffer);
	indices=index_buffer->index_buffer;
	WWASSERT(indices);
	indices+=state->start_index;
	indices+=state->sorting_state.iba_offset;

	for (int i=0;i<state->polygon_count;++i) {
		unsigned short idx1=indices[i*3]-state->min_vertex_index;
		unsigned short idx2=indices[i*3+1]-state->min_vertex_index;
		unsigned short idx3=indices[i*3+2]-state->min_vertex_index;
		WWASSERT(idx1<state->vertex_count);
		WWASSERT(idx2<state->vertex_count);
		WWASSERT(idx3<state->vertex_count);
	}
#endif // DEBUG_CRASHING
}

// ----------------------------------------------------------------------------
//
// Insert triangles to the sorting system, with no bounding information.
//
// ----------------------------------------------------------------------------

void SortingRendererClass::Insert_Triangles(
	unsigned short start_index,
	unsigned short polygon_count,
	unsigned short min_vertex_index,
	unsigned short vertex_count)
{
	Insert_Triangles(SphereClass(),start_index,polygon_count,min_vertex_index,vertex_count);
}

// ----------------------------------------------------------------------------
//
// Flush all sorting polygons.
//
// ----------------------------------------------------------------------------

void Release_Refs(SortingNodeStruct* state)
{
	int i;
	for (i=0;i<MAX_VERTEX_STREAMS;++i) {
		REF_PTR_RELEASE(state->sorting_state.vertex_buffers[i]);
	}
	REF_PTR_RELEASE(state->sorting_state.index_buffer);
	REF_PTR_RELEASE(state->sorting_state.material);
	for (i=0;i<DX8Wrapper::Get_Current_Caps()->Get_Max_Textures_Per_Pass();++i)
	{
		REF_PTR_RELEASE(state->sorting_state.Textures[i]);
	}
}

static unsigned overlapping_node_count;
static unsigned overlapping_polygon_count;
static unsigned overlapping_vertex_count;
static const unsigned MAX_OVERLAPPING_NODES=4096;
static SortingNodeStruct* overlapping_nodes[MAX_OVERLAPPING_NODES];

// ----------------------------------------------------------------------------

void SortingRendererClass::Insert_To_Sorted_List(SortingNodeStruct *state)
{
	/// @todo lorenzen sez use a bucket sort here... and stop copying so much data so many times

	for (SortingNodeStructList::iterator node = sorted_list.begin(); node != sorted_list.end(); ++node)
	{
		if (state->transformed_center.Z > (*node)->transformed_center.Z) {
			sorted_list.insert(node, state);
			return;
		}
	}

	sorted_list.push_back(state);
}

// ----------------------------------------------------------------------------

void SortingRendererClass::Insert_To_Sorting_Pool(SortingNodeStruct* state)
{
	if (overlapping_node_count>=MAX_OVERLAPPING_NODES) {
		Release_Refs(state);
		delete state;
		WWASSERT(0);
		return;
	}

	overlapping_nodes[overlapping_node_count]=state;
	overlapping_vertex_count+=state->vertex_count;
	overlapping_polygon_count+=state->polygon_count;
	overlapping_node_count++;
}

// ----------------------------------------------------------------------------
//static unsigned prevLight = 0xffffffff;

static bool Same_Render_State(const RenderStateStruct& a, const RenderStateStruct& b)
{
	if (a.shader.Get_Bits() != b.shader.Get_Bits() || a.material != b.material)
	{
		return false;
	}

	for (int i = 0; i < DX8Wrapper::Get_Current_Caps()->Get_Max_Textures_Per_Pass(); ++i)
	{
		if (a.Textures[i] != b.Textures[i])
		{
			return false;
		}
	}

	if (memcmp(&a.world, &b.world, sizeof(a.world)) != 0 ||
	    memcmp(&a.view, &b.view, sizeof(a.view)) != 0)
	{
		return false;
	}

	if (a.material->Get_Lighting() &&
	    (memcmp(a.LightEnable, b.LightEnable, sizeof(a.LightEnable)) != 0 ||
	     memcmp(a.Lights, b.Lights, sizeof(a.Lights)) != 0))
	{
		return false;
	}

	return true;
}

static void Apply_Render_State(RenderStateStruct& render_state)
{
	Renderer::Set_Shader(render_state.shader);

	Renderer::Set_Material(render_state.material);

	for (int i=0;i<DX8Wrapper::Get_Current_Caps()->Get_Max_Textures_Per_Pass();++i)
	{
		Renderer::Set_Texture(i,render_state.Textures[i]);
	}

	DX8Wrapper::_Set_DX8_Transform(D3DTS_WORLD,render_state.world);
	DX8Wrapper::_Set_DX8_Transform(D3DTS_VIEW,render_state.view);


	if (!render_state.material->Get_Lighting())
		return;	//no point changing lights if they are ignored.
  //prevLight = render_state.lightsHash;

	if (render_state.LightEnable[0]) {
		DX8Wrapper::Set_DX8_Light(0,&render_state.Lights[0]);
		if (render_state.LightEnable[1]) {
			DX8Wrapper::Set_DX8_Light(1,&render_state.Lights[1]);
			if (render_state.LightEnable[2]) {
				DX8Wrapper::Set_DX8_Light(2,&render_state.Lights[2]);
				if (render_state.LightEnable[3]) {
					DX8Wrapper::Set_DX8_Light(3,&render_state.Lights[3]);
				}
				else {
					DX8Wrapper::Set_DX8_Light(3,nullptr);
				}
			}
			else {
				DX8Wrapper::Set_DX8_Light(2,nullptr);
			}
		}
		else {
			DX8Wrapper::Set_DX8_Light(1,nullptr);
		}
	}
	else {
		DX8Wrapper::Set_DX8_Light(0,nullptr);
	}


}

// ----------------------------------------------------------------------------

#if defined(DEBUG_LOGGING) && defined(_MSC_VER)
// Reborn: Capture scalar values before memcpy so the crash log does not dereference damaged render state.
struct RebornSortingCopySnapshot
{
	unsigned nodes, polygons, vertices, requested, allocated, node, copied;
	unsigned sourceCapacity, vbaOffset, baseOffset, minVertex, count;
	const void* sourceBuffer;
	const void* source;
	const void* destination;
};

// ----------------------------------------------------------------------------
/** Reborn: Write the exact failing copy and propagate the original exception to the crash handler. */
// ----------------------------------------------------------------------------
static int RebornLogSortingCopyException(EXCEPTION_POINTERS* exception, const RebornSortingCopySnapshot& s)
{
	const EXCEPTION_RECORD* record = exception->ExceptionRecord;
	DEBUG_LOG(("Reborn: SortingPool COPY_CRASH code=0x%08lX instruction=%p access=%lu address=%p",
		record->ExceptionCode, record->ExceptionAddress,
		record->NumberParameters >= 2 ? (unsigned long)record->ExceptionInformation[0] : 0UL,
		record->NumberParameters >= 2 ? (void*)record->ExceptionInformation[1] : nullptr));
	DEBUG_LOG(("Reborn: SortingPool COPY_CRASH nodes=%u polygons=%u vertices=%u requested=%u allocated=%u node=%u copied=%u sourceCapacity=%u vba=%u base=%u min=%u count=%u bytes=%u sourceBuffer=%p source=%p destination=%p",
		s.nodes, s.polygons, s.vertices, s.requested, s.allocated, s.node, s.copied,
		s.sourceCapacity, s.vbaOffset, s.baseOffset, s.minVertex, s.count,
		(unsigned)(sizeof(VertexFormatXYZNDUV2) * s.count), s.sourceBuffer, s.source, s.destination));
	return EXCEPTION_CONTINUE_SEARCH;
}

// ----------------------------------------------------------------------------
/** Reborn: Keep memcpy diagnostics outside Flush_Sorting_Pool's C++ lock scope for MSVC SEH compatibility. */
// ----------------------------------------------------------------------------
static void RebornCopySortingVertices(void* destination, const void* source, unsigned count, const RebornSortingCopySnapshot& snapshot)
{
	__try
	{
		memcpy(destination, source, sizeof(VertexFormatXYZNDUV2) * count);
	}
	__except (RebornLogSortingCopyException(GetExceptionInformation(), snapshot))
	{
		// Reborn: Unreachable; the diagnostic filter never consumes the exception.
	}
}
#endif

// ----------------------------------------------------------------------------
/** Reborn: Preserve global transparency order while batching oversized pools into 16-bit vertex/index buffers. */
// ----------------------------------------------------------------------------
void SortingRendererClass::RebornFlushLargeSortingPool()
{
	TempIndexStruct* tis = Get_Temp_Index_Array(overlapping_polygon_count);
	// Reborn: Keep source-local indices until after the entire pool has been depth-sorted; global indices would overflow.
	unsigned polygon_offset = 0;
	for (unsigned node_id = 0; node_id < overlapping_node_count; ++node_id) {
		const SortingNodeStruct* state = overlapping_nodes[node_id];
		const SortingVertexBufferClass* vb = static_cast<SortingVertexBufferClass*>(state->sorting_state.vertex_buffers[0]);
		const SortingIndexBufferClass* ib = static_cast<SortingIndexBufferClass*>(state->sorting_state.index_buffer);
		WWASSERT(vb && ib);
		const unsigned source_offset = (unsigned)state->sorting_state.vba_offset +
			state->sorting_state.index_base_offset + state->min_vertex_index;
		WWASSERT(source_offset + state->vertex_count <= vb->Get_Vertex_Count());
		const VertexFormatXYZNDUV2* vertices = vb->VertexBuffer + source_offset;
		const unsigned short* indices = ib->index_buffer + state->start_index + state->sorting_state.iba_offset;
		const Matrix4x4 mtx = To_Matrix4x4(state->sorting_state.view) * To_Matrix4x4(state->sorting_state.world);
		const bool identity_z = mtx[2][0] == 0.0f && mtx[2][1] == 0.0f && mtx[2][3] == 0.0f && mtx[2][2] == 1.0f;
		for (unsigned i = 0; i < state->polygon_count; ++i) {
			TempIndexStruct& triangle = tis[polygon_offset++];
			triangle.tri.i = indices[i * 3] - state->min_vertex_index;
			triangle.tri.j = indices[i * 3 + 1] - state->min_vertex_index;
			triangle.tri.k = indices[i * 3 + 2] - state->min_vertex_index;
			WWASSERT(triangle.tri.i < state->vertex_count);
			WWASSERT(triangle.tri.j < state->vertex_count);
			WWASSERT(triangle.tri.k < state->vertex_count);
			const VertexFormatXYZNDUV2& v1 = vertices[triangle.tri.i];
			const VertexFormatXYZNDUV2& v2 = vertices[triangle.tri.j];
			const VertexFormatXYZNDUV2& v3 = vertices[triangle.tri.k];
			triangle.idx = (unsigned short)node_id;
			triangle.z = identity_z ? (v1.z + v2.z + v3.z) / 3.0f :
				(mtx[2][0] * (v1.x + v2.x + v3.x) + mtx[2][1] * (v1.y + v2.y + v3.y) +
					mtx[2][2] * (v1.z + v2.z + v3.z)) / 3.0f + mtx[2][3];
			DEBUG_ASSERTCRASH((!_isnan(triangle.z) && _finite(triangle.z)), ("Triangle has invalid center"));
		}
	}
	WWASSERT(polygon_offset == overlapping_polygon_count);
	Sort(tis, tis + overlapping_polygon_count);

	// Reborn: Expand each sorted triangle into three vertices so even interleaved nodes need no overflowing global remap.
	const unsigned max_triangles = 65535 / 3;
	for (unsigned offset = 0; offset < overlapping_polygon_count; ) {
		const unsigned remaining = overlapping_polygon_count - offset;
		const unsigned count = remaining < max_triangles ? remaining : max_triangles;
		DynamicVBAccessClass vb_access(BUFFER_TYPE_DYNAMIC_DX8, dynamic_fvf_type, (unsigned short)(count * 3));
		{
			DynamicVBAccessClass::WriteLockClass lock(&vb_access);
			VertexFormatXYZNDUV2* destination = lock.Get_Formatted_Vertex_Array();
			for (unsigned i = 0; i < count; ++i) {
				const TempIndexStruct& triangle = tis[offset + i];
				const SortingNodeStruct* state = overlapping_nodes[triangle.idx];
				const SortingVertexBufferClass* vb = static_cast<SortingVertexBufferClass*>(state->sorting_state.vertex_buffers[0]);
				const VertexFormatXYZNDUV2* source = vb->VertexBuffer + state->sorting_state.vba_offset +
					state->sorting_state.index_base_offset + state->min_vertex_index;
				destination[i * 3] = source[triangle.tri.i];
				destination[i * 3 + 1] = source[triangle.tri.j];
				destination[i * 3 + 2] = source[triangle.tri.k];
			}
		}
		DynamicIBAccessClass ib_access(BUFFER_TYPE_DYNAMIC_DX8, (unsigned short)(count * 3));
		{
			DynamicIBAccessClass::WriteLockClass lock(&ib_access);
			unsigned short* indices = lock.Get_Index_Array();
			for (unsigned i = 0; i < count * 3; ++i) indices[i] = (unsigned short)i;
		}
		DX8Wrapper::Set_Index_Buffer(ib_access, 0);
		DX8Wrapper::Set_Vertex_Buffer(vb_access);
		DX8Wrapper::Apply_Render_State_Changes();
		// Reborn: Only merge adjacent triangles with the same render state, retaining the original global sorted order.
		for (unsigned first = 0; first < count; ) {
			const unsigned node_id = tis[offset + first].idx;
			unsigned end = first + 1;
			while (end < count && tis[offset + end].idx == node_id) ++end;
			Apply_Render_State(overlapping_nodes[node_id]->sorting_state);
			DX8Wrapper::Draw_Triangles((unsigned short)(first * 3), (unsigned short)(end - first),
				(unsigned short)(first * 3), (unsigned short)((end - first) * 3));
			first = end;
		}
		offset += count;
	}
}

// ----------------------------------------------------------------------------

void SortingRendererClass::Flush_Sorting_Pool()
{
	if (!overlapping_node_count) return;

	SNAPSHOT_SAY(("SortingSystem - Flush"));

	// Fill dynamic index buffer with sorting index buffer vertices
	TempIndexStruct* tis=Get_Temp_Index_Array(overlapping_polygon_count);

	// Reborn: Retain the original fast path for ordinary scenes; never narrow an oversized vertex request to 16 bits.
	if (overlapping_vertex_count > 65535) {
		RebornFlushLargeSortingPool();
	} else {
	unsigned vertexAllocCount = overlapping_vertex_count;
	if (DynamicVBAccessClass::Get_Default_Vertex_Count() < DEFAULT_SORTING_VERTEX_COUNT)
		vertexAllocCount = DEFAULT_SORTING_VERTEX_COUNT;	//make sure that we force the DX8 dynamic vertex buffer to maximum size
	if (overlapping_vertex_count > vertexAllocCount)
		vertexAllocCount = overlapping_vertex_count;
	// Reborn: A configured minimum is not permission to exceed the 16-bit buffer capacity.
	if (vertexAllocCount > 65535) vertexAllocCount = 65535;
	WWASSERT(vertexAllocCount >= overlapping_vertex_count && vertexAllocCount <= 65535);
	DynamicVBAccessClass dyn_vb_access(BUFFER_TYPE_DYNAMIC_DX8,dynamic_fvf_type,vertexAllocCount/*overlapping_vertex_count*/);
	{
		DynamicVBAccessClass::WriteLockClass lock(&dyn_vb_access);
		VertexFormatXYZNDUV2* dest_verts=(VertexFormatXYZNDUV2 *)lock.Get_Formatted_Vertex_Array();

		unsigned polygon_array_offset=0;
		unsigned vertex_array_offset=0;
		for (unsigned node_id=0;node_id<overlapping_node_count;++node_id) {
			SortingNodeStruct* state=overlapping_nodes[node_id];
			VertexFormatXYZNDUV2* src_verts=nullptr;
			SortingVertexBufferClass* vertex_buffer=static_cast<SortingVertexBufferClass*>(state->sorting_state.vertex_buffers[0]);
			WWASSERT(vertex_buffer);
			src_verts=vertex_buffer->VertexBuffer;
			WWASSERT(src_verts);
			src_verts+=state->sorting_state.vba_offset;
			src_verts+=state->sorting_state.index_base_offset;
			src_verts+=state->min_vertex_index;

			// If you have a crash in here and "dest_verts" points to illegal memory area,
			// it is because D3D is in illegal state, and the only known cure is rebooting.
			// This illegal state is usually caused by Quake3-engine powered games such as MOHAA.
#if defined(DEBUG_LOGGING) && defined(_MSC_VER)
			// Reborn: Retain exact copy details; emit diagnostics only if this memcpy raises an exception.
			RebornSortingCopySnapshot snapshot = {
				overlapping_node_count, overlapping_polygon_count, overlapping_vertex_count, vertexAllocCount,
				(unsigned)dyn_vb_access.Get_Vertex_Count(), node_id, vertex_array_offset,
				(unsigned)vertex_buffer->Get_Vertex_Count(), (unsigned)state->sorting_state.vba_offset,
				(unsigned)state->sorting_state.index_base_offset, (unsigned)state->min_vertex_index,
				(unsigned)state->vertex_count, vertex_buffer->VertexBuffer, src_verts, dest_verts
			};
			RebornCopySortingVertices(dest_verts, src_verts, state->vertex_count, snapshot);
#else
			memcpy(dest_verts, src_verts, sizeof(VertexFormatXYZNDUV2)*state->vertex_count);
#endif
			dest_verts += state->vertex_count;

			const Matrix4x4 mtx=To_Matrix4x4(state->sorting_state.view)*To_Matrix4x4(state->sorting_state.world);

			unsigned short* indices=nullptr;
			SortingIndexBufferClass* index_buffer=static_cast<SortingIndexBufferClass*>(state->sorting_state.index_buffer);
			WWASSERT(index_buffer);
			indices=index_buffer->index_buffer;
			WWASSERT(indices);
			indices+=state->start_index;
			indices+=state->sorting_state.iba_offset;

			if (mtx[2][0] == 0.0f && mtx[2][1] == 0.0f && mtx[2][3] == 0.0f && mtx[2][2] == 1.0f) {
				// The common case for particle systems.
				for (int i=0;i<state->polygon_count;++i) {
					unsigned short idx1=indices[i*3]-state->min_vertex_index;
					unsigned short idx2=indices[i*3+1]-state->min_vertex_index;
					unsigned short idx3=indices[i*3+2]-state->min_vertex_index;
					WWASSERT(idx1<state->vertex_count);
					WWASSERT(idx2<state->vertex_count);
					WWASSERT(idx3<state->vertex_count);
					const VertexFormatXYZNDUV2 *v1 = src_verts + idx1;
					const VertexFormatXYZNDUV2 *v2 = src_verts + idx2;
					const VertexFormatXYZNDUV2 *v3 = src_verts + idx3;
					unsigned array_index=i+polygon_array_offset;
					WWASSERT(array_index<overlapping_polygon_count);
					TempIndexStruct *tis_ptr = tis + array_index;
					tis_ptr->tri.i = idx1 + vertex_array_offset;
					tis_ptr->tri.j = idx2 + vertex_array_offset;
					tis_ptr->tri.k = idx3 + vertex_array_offset;
					tis_ptr->idx = node_id;
					tis_ptr->z = (v1->z + v2->z + v3->z)/3.0f;
					DEBUG_ASSERTCRASH((! std::isnan(tis_ptr->z) && std::isfinite(tis_ptr->z)), ("Triangle has invalid center"));
				}
			} else {
				for (int i=0;i<state->polygon_count;++i) {
					unsigned short idx1=indices[i*3]-state->min_vertex_index;
					unsigned short idx2=indices[i*3+1]-state->min_vertex_index;
					unsigned short idx3=indices[i*3+2]-state->min_vertex_index;
					WWASSERT(idx1<state->vertex_count);
					WWASSERT(idx2<state->vertex_count);
					WWASSERT(idx3<state->vertex_count);
					const VertexFormatXYZNDUV2 *v1 = src_verts + idx1;
					const VertexFormatXYZNDUV2 *v2 = src_verts + idx2;
					const VertexFormatXYZNDUV2 *v3 = src_verts + idx3;
					unsigned array_index=i+polygon_array_offset;
					WWASSERT(array_index<overlapping_polygon_count);
					TempIndexStruct *tis_ptr = tis + array_index;
					tis_ptr->tri.i = idx1 + vertex_array_offset;
					tis_ptr->tri.j = idx2 + vertex_array_offset;
					tis_ptr->tri.k = idx3 + vertex_array_offset;
					tis_ptr->idx = node_id;
					tis_ptr->z = (mtx[2][0]*(v1->x + v2->x + v3->x) +
												mtx[2][1]*(v1->y + v2->y + v3->y) +
												mtx[2][2]*(v1->z + v2->z + v3->z))/3.0f + mtx[2][3];
					DEBUG_ASSERTCRASH((! std::isnan(tis_ptr->z) && std::isfinite(tis_ptr->z)), ("Triangle has invalid center"));
				}
			}

			polygon_array_offset+=state->polygon_count;
			vertex_array_offset+=state->vertex_count;
		}
	}

	Sort(tis, tis + overlapping_polygon_count);

	// TheSuperHackers @fix stephanmeesters 10/06/2026
	// Split rendering into chunks to prevent a crash when exceeding the 16-bit index buffer limit.
	constexpr const unsigned MAX_INDEX_CHUNK = 65535;
	unsigned chunkOffset = 0;
	while (chunkOffset < overlapping_polygon_count)
	{
		unsigned chunkCount = overlapping_polygon_count - chunkOffset;
		if (chunkCount * 3 > MAX_INDEX_CHUNK) {
			chunkCount = MAX_INDEX_CHUNK / 3;
		}
		const unsigned chunkEnd = chunkOffset + chunkCount;

		DynamicIBAccessClass dyn_ib_access(BUFFER_TYPE_DYNAMIC_DX8,chunkCount*3);
		{
			DynamicIBAccessClass::WriteLockClass lock(&dyn_ib_access);
			ShortVectorIStruct* sorted_polygon_index_array=(ShortVectorIStruct*)lock.Get_Index_Array();

			for (unsigned a=0;a<chunkCount;++a) {
				sorted_polygon_index_array[a]=tis[chunkOffset + a].tri;
			}
		}

		// Set index buffer and render!

		Renderer::Set_Index_Buffer(dyn_ib_access,0); // Override with this buffer (do something to prevent need for this!)
		Renderer::Set_Vertex_Buffer(dyn_vb_access); // Override with this buffer (do something to prevent need for this!)

		Renderer::Apply_Render_State_Changes();

		// TheSuperHackers @performance stephanmeesters 21/11/2026 Batch consecutive triangles of different nodes when they share the same render state.
		unsigned start = chunkOffset;
		while (start < chunkEnd)
		{
			SortingNodeStruct* start_node = overlapping_nodes[tis[start].idx];

			unsigned end;
			for (end = start + 1; end < chunkEnd; ++end)
			{
				SortingNodeStruct* node = overlapping_nodes[tis[end].idx];
				if (node != start_node && !Same_Render_State(start_node->sorting_state, node->sorting_state))
				{
					break;
				}
			}

			Apply_Render_State(start_node->sorting_state);
			Renderer::Draw_Triangles((start - chunkOffset) * 3, end - start, 0, overlapping_vertex_count);
			start = end;
		}

		chunkOffset += chunkCount;
	}
	} // Reborn: Both rendering paths share the existing reference cleanup below.

	// Release all references and return nodes back to the clean list for the frame...
	for (unsigned node_id=0;node_id<overlapping_node_count;++node_id) {
		SortingNodeStruct* state=overlapping_nodes[node_id];
		Release_Refs(state);
		clean_list.push_front(state);
	}
	overlapping_node_count=0;
	overlapping_polygon_count=0;
	overlapping_vertex_count=0;

	SNAPSHOT_SAY(("SortingSystem - Done flushing"));

}

// ----------------------------------------------------------------------------

void SortingRendererClass::Flush()
{
	WWPROFILE("SortingRenderer::Flush");
	Matrix4x4 old_view;
	Matrix4x4 old_world;
	Renderer::Get_Transform(RenderTransform_View,old_view);
	Renderer::Get_Transform(RenderTransform_World,old_world);

	// TheSuperHackers @perf stephanmeesters 04/07/2026
	// Splice nodes that have no bounding information (Z=0.0) at the correct location into the sorted list.
	SortingNodeStructList::iterator node = sorted_list.begin();
	while (node != sorted_list.end() && (*node)->transformed_center.Z > 0.0f) {
		++node;
	}
	sorted_list.splice(node, unsorted_list);

	while (!sorted_list.empty()) {
		SortingNodeStruct* state = sorted_list.front();
		sorted_list.pop_front();

		if ((state->sorting_state.index_buffer_type==BUFFER_TYPE_SORTING || state->sorting_state.index_buffer_type==BUFFER_TYPE_DYNAMIC_SORTING) &&
			(state->sorting_state.vertex_buffer_types[0]==BUFFER_TYPE_SORTING || state->sorting_state.vertex_buffer_types[0]==BUFFER_TYPE_DYNAMIC_SORTING)) {
			Insert_To_Sorting_Pool(state);
		}
		else {
			DX8Wrapper::Set_Render_State(state->sorting_state);
			Renderer::Draw_Triangles(state->start_index,state->polygon_count,state->min_vertex_index,state->vertex_count);
			DX8Wrapper::Release_Render_State();
			Release_Refs(state);
			clean_list.push_front(state);
		}
	}

	bool old_enable=DX8Wrapper::_Is_Triangle_Draw_Enabled();
	DX8Wrapper::_Enable_Triangle_Draw(_EnableTriangleDraw);
	Flush_Sorting_Pool();
	DX8Wrapper::_Enable_Triangle_Draw(old_enable);

	Renderer::Set_Index_Buffer(nullptr,0);
	Renderer::Set_Vertex_Buffer(nullptr);
	total_sorting_vertices=0;

	DynamicIBAccessClass::_Reset(false);
	DynamicVBAccessClass::_Reset(false);


	Renderer::Set_Transform(RenderTransform_View,old_view);
	Renderer::Set_Transform(RenderTransform_World,old_world);

}

// ----------------------------------------------------------------------------

void SortingRendererClass::Deinit()
{
	//
	//	Flush the sorted list
	//
	while (!sorted_list.empty()) {
		delete sorted_list.front();
		sorted_list.pop_front();
	}

	//
	//	Flush the unsorted list
	//
	while (!unsorted_list.empty()) {
		delete unsorted_list.front();
		unsorted_list.pop_front();
	}

	//
	//	Flush the clean list
	//
	while (!clean_list.empty()) {
		delete clean_list.front();
		clean_list.pop_front();
	}

	delete[] temp_index_array;
	temp_index_array=nullptr;
	temp_index_array_count=0;
}
