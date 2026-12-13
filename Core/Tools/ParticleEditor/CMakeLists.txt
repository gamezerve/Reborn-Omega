set(PARTICLEED_SRC
    "CButtonShowColor.cpp"
    "CButtonShowColor.h"
    "CColorAlphaDialog.cpp"
    "CColorAlphaDialog.h"
    "CSwitchesDialog.cpp"
    "CSwitchesDialog.h"
    "EmissionTypePanels.cpp"
    "EmissionTypePanels.h"
    "ISwapablePanel.h"
    "MoreParmsDialog.cpp"
    "MoreParmsDialog.h"
    "ParticleEditor.cpp"
    "ParticleEditor.h"
    "ParticleEditorDialog.cpp"
    "ParticleEditorDialog.h"
    "ParticleEditorExport.h"
    "ParticleTypePanels.cpp"
    "ParticleTypePanels.h"
    "Resource.h"
    "ShaderTypePanels.cpp"
    "ShaderTypePanels.h"
    "StdAfx.cpp"
    "StdAfx.h"
    "VelocityTypePanels.cpp"
    "VelocityTypePanels.h"
)

add_library(core_particleeditor SHARED)
set_target_properties(core_particleeditor PROPERTIES PREFIX "")

set_target_file_info(core_particleeditor
    OUTPUT_NAME ParticleEditor
    OUTPUT_SUFFIX
    DESCRIPTION "Particle Editor"
    RC_FILE ParticleEditor.rc
)

target_sources(core_particleeditor PRIVATE ${PARTICLEED_SRC})

target_include_directories(core_particleeditor PRIVATE
    include
    res
    # Reborn: Shared GameCommon.h requires the Generals Online definitions when building this standalone tool.
    "${CMAKE_SOURCE_DIR}/GeneralsMD/Code/GameEngine/Include"
)

target_link_libraries(core_particleeditor PRIVATE
    corei_always_no_pch
    corei_gameengine_include
    corei_libraries_source_wwvegas
    stlport
)

if(WIN32 OR "${CMAKE_SYSTEM}" MATCHES "Windows")
    target_link_options(core_particleeditor PRIVATE /NODEFAULTLIB:libci.lib /NODEFAULTLIB:libc.lib)
    target_compile_definitions(core_particleeditor PRIVATE _AFXDLL)
    target_sources(core_particleeditor PRIVATE ParticleEditor.rc)
    set_target_properties(core_particleeditor PROPERTIES OUTPUT_NAME "ParticleEditor${RTS_BUILD_OUTPUT_SUFFIX}")
else()
    set_target_properties(core_particleeditor PROPERTIES OUTPUT_NAME "particleeditor${RTS_BUILD_OUTPUT_SUFFIX}")
endif()
