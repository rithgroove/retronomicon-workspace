add_executable(conversation-console
    main.cpp
)

target_link_libraries(conversation-console
    PRIVATE
        Retronomicon::Conversation
)

target_compile_definitions(conversation-console
    PRIVATE
        RETRONOMICON_DEFAULT_CONVERSATION_PATH="${RETRONOMICON_EXAMPLE_ASSET_DIR}/conversation/conversation.json"
        RETRONOMICON_CHARACTER_CATALOG="${RETRONOMICON_EXAMPLE_ASSET_DIR}/conversation/characters.json"
        RETRONOMICON_ASSET_ROOT="${RETRONOMICON_EXAMPLE_ASSET_DIR}/.."
)
