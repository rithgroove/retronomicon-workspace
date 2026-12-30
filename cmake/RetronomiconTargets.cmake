# Include after adding the desired modules. Keep existing concrete targets for
# --target builds and for consumers pinned to older module releases.
function(retronomicon_alias name concrete)
    if(TARGET ${concrete} AND NOT TARGET Retronomicon::${name})
        add_library(Retronomicon::${name} ALIAS ${concrete})
    endif()
endfunction()

# Core, Graphics and Input already declare their own public aliases.
retronomicon_alias(Engine retronomicon)
retronomicon_alias(Conversation retronomicon-conversation)
retronomicon_alias(Platformer retronomicon-platformer)
retronomicon_alias(CardBattle retronomicon-card-battle)
retronomicon_alias(PlatformerDemo platformer-demo-game)

retronomicon_alias(Lua retronomicon-scripting-lua)
retronomicon_alias(Python retronomicon-scripting-python)
if(RETRONOMICON_SCRIPTING_TARGET)
    retronomicon_alias(Scripting ${RETRONOMICON_SCRIPTING_TARGET})
endif()

retronomicon_alias(SDL retronomicon-sdl)
retronomicon_alias(OpenGL retronomicon-opengl)
retronomicon_alias(Vulkan retronomicon-vulkan)
retronomicon_alias(DirectX retronomicon-directx)
retronomicon_alias(SDLMixer retronomicon-audio-sdl-mixer)
retronomicon_alias(OpenAL retronomicon-audio-openal)
retronomicon_alias(XAudio2 retronomicon-audio-xaudio2)

if(RETRONOMICON_GRAPHICS_TARGET)
    retronomicon_alias(GraphicsBackend ${RETRONOMICON_GRAPHICS_TARGET})
endif()
if(RETRONOMICON_AUDIO_TARGET)
    retronomicon_alias(Audio ${RETRONOMICON_AUDIO_TARGET})
endif()
