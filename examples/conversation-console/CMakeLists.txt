add_executable(conversation-console
    main.cpp
)

target_link_libraries(conversation-console
    PRIVATE
        retronomicon-conversation
)

target_compile_definitions(conversation-console
    PRIVATE
        RETRONOMICON_DEFAULT_CONVERSATION_PATH="${RETRONOMICON_EXAMPLE_ASSET_DIR}/conversation/conversation.json"
)
