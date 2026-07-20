#ifndef CORDPP_INTENTS_H
#define CORDPP_INTENTS_H

#include "Common.h"
#include "FlagUtils.h"

namespace cordpp
{
    enum class Intents : uint32
    {
        Guilds = 1u << 0,
        GuildMembers = 1u << 1,
        GuildModeration = 1u << 2,
        GuildExpressions = 1u << 3,
        GuildIntegrations = 1u << 4,
        GuildWebhooks = 1u << 5,
        GuildInvites = 1u << 6,
        GuildVoiceStates = 1u << 7,
        GuildPresences = 1u << 8,
        GuildMessages = 1u << 9,
        GuildMessageReactions = 1u << 10,
        GuildMessageTyping = 1u << 11,
        DirectMessages = 1u << 12,
        DirectMessageReactions = 1u << 13,
        DirectMessageTyping = 1u << 14,
        MessageContent = 1u << 15,
        GuildScheduledEvents = 1u << 16,
        AutoModerationConfiguration = 1u << 20,
        AutoModerationExecution = 1u << 21,
        GuildMessagePolls = 1u << 24,
        DirectMessagePolls = 1u << 25
    };

    template<>
    struct FlagsEnableBitmaskOperators<Intents> {
        static constexpr bool enable_bitmask = true;
    };
}

#endif
