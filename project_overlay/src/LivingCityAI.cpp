
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

namespace LivingCityAI {

// ------------------------------------------------------------
// Living City AI
// GTA San Andreas Android 2.10 ARM64
// Core prototype: NPC profiles, trust, friendship, commands,
// dialogue generation, follow requests and configuration.
// ------------------------------------------------------------

static constexpr const char* MOD_NAME = "Living City AI";
static constexpr int CONFIG_VERSION = 1;

enum class NPCType {
    Civilian,
    GangMember,
    Police,
    Denise,
    Sweet,
    Ryder,
    BigSmoke,
    Unknown
};

enum class Mood {
    Calm,
    Happy,
    Angry,
    Nervous,
    Friendly,
    Suspicious
};

struct NPCProfile {
    std::string id;
    std::string displayName;
    NPCType type = NPCType::Civilian;
    Mood mood = Mood::Calm;

    int trust = 0;
    int friendship = 0;
    int respect = 0;

    bool knowsPlayer = false;
    bool canFollow = false;
    bool following = false;
    bool available = true;

    float familiarity = 0.0f;
    float lastInteraction = 0.0f;
};

struct PlayerStats {
    int money = 0;
    int respect = 0;
    int wantedLevel = 0;
    int health = 100;
    int stamina = 100;
};

struct Config {
    bool enabled = true;
    bool showDialogue = true;
    bool allowFollowRequests = true;
    bool useOnlineAI = false;

    std::string language = "en";
    std::string aiEndpoint = "";
    std::string playerName = "CJ";

    int interactionDistance = 5;
    int maxDialogueLength = 180;
};

struct Dialogue {
    std::string speaker;
    std::string text;
};

class LivingCity {
private:
    mutable std::mutex mutex_;

    Config config_;
    PlayerStats player_;

    std::map<std::string, NPCProfile> npcs_;
    std::vector<Dialogue> dialogueHistory_;

    std::string activeNPC_;

    static std::string lower(std::string value) {
        std::transform(
            value.begin(),
            value.end(),
            value.begin(),
            [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            }
        );
        return value;
    }

    static int clampValue(int value, int low, int high) {
        return std::max(low, std::min(value, high));
    }

    static std::string trim(const std::string& value) {
        const auto first = value.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) return "";

        const auto last = value.find_last_not_of(" \t\r\n");
        return value.substr(first, last - first + 1);
    }

    void addDialogueLocked(
        const std::string& speaker,
        const std::string& message
    ) {
        dialogueHistory_.push_back({speaker, message});

        if (dialogueHistory_.size() > 80) {
            dialogueHistory_.erase(dialogueHistory_.begin());
        }
    }

    NPCProfile* findNPCLocked(const std::string& id) {
        auto it = npcs_.find(id);
        if (it == npcs_.end()) return nullptr;
        return &it->second;
    }

    std::string relationshipText(const NPCProfile& npc) const {
        if (npc.friendship >= 80) return "very close friend";
        if (npc.friendship >= 50) return "good friend";
        if (npc.friendship >= 20) return "friendly acquaintance";
        if (npc.trust >= 20) return "somewhat trusting";
        if (npc.trust <= -30) return "does not trust the player";
        return "stranger";
    }

    std::string makeGreeting(const NPCProfile& npc) const {
        switch (npc.type) {
            case NPCType::Denise:
                return "Hey CJ! Good to see you again.";

            case NPCType::Sweet:
                return "What's happening, CJ?";

            case NPCType::Ryder:
                return "Yo, CJ. What's up?";

            case NPCType::BigSmoke:
                return "CJ! Good to see you, man.";

            case NPCType::GangMember:
                return "What's up? You from around here?";

            case NPCType::Police:
                return "Hello. Keep things peaceful.";

            case NPCType::Civilian:
                return "Hey there. How's your day going?";

            default:
                return "Hello there.";
        }
    }

    std::string makeReply(
        const NPCProfile& npc,
        const std::string& input
    ) const {
        const std::string message = lower(trim(input));

        if (message.empty()) {
            return "I didn't catch that. Say something.";
        }

        if (message.find("hello") != std::string::npos ||
            message.find("hi") != std::string::npos) {
            return makeGreeting(npc);
        }

        if (message.find("follow") != std::string::npos) {
            return "You want me to come with you? Ask me to follow.";
        }

        if (message.find("money") != std::string::npos) {
            return "Money is useful, but don't get yourself into trouble.";
        }

        if (message.find("how are you") != std::string::npos) {
            return npc.mood == Mood::Angry
                ? "I've had better days."
                : "I'm doing alright. Thanks for asking.";
        }

        if (message.find("friend") != std::string::npos) {
            return "Friendship takes time. Keep treating people right.";
        }

        if (npc.friendship >= 80) {
            return "You know I'm always glad to see you, CJ.";
        }

        if (npc.trust < -20) {
            return "I'm not sure I trust you yet.";
        }

        return "That's interesting. Tell me more.";
    }

public:
    LivingCity() {
        registerDefaultNPCs();
    }

    void registerDefaultNPCs() {
        std::lock_guard<std::mutex> lock(mutex_);

        NPCProfile denise;
        denise.id = "denise";
        denise.displayName = "Denise";
        denise.type = NPCType::Denise;
        denise.friendship = 10;
        denise.trust = 10;
        denise.canFollow = true;
        npcs_[denise.id] = denise;

        NPCProfile sweet;
        sweet.id = "sweet";
        sweet.displayName = "Sweet";
        sweet.type = NPCType::Sweet;
        sweet.friendship = 30;
        sweet.trust = 35;
        sweet.canFollow = true;
        npcs_[sweet.id] = sweet;

        NPCProfile ryder;
        ryder.id = "ryder";
        ryder.displayName = "Ryder";
        ryder.type = NPCType::Ryder;
        ryder.friendship = 25;
        ryder.trust = 20;
        ryder.canFollow = true;
        npcs_[ryder.id] = ryder;

        NPCProfile smoke;
        smoke.id = "big_smoke";
        smoke.displayName = "Big Smoke";
        smoke.type = NPCType::BigSmoke;
        smoke.friendship = 30;
        smoke.trust = 25;
        smoke.canFollow = true;
        npcs_[smoke.id] = smoke;
    }

    void setConfig(const Config& config) {
        std::lock_guard<std::mutex> lock(mutex_);
        config_ = config;
    }

    Config getConfig() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return config_;
    }

    void setPlayerStats(const PlayerStats& stats) {
        std::lock_guard<std::mutex> lock(mutex_);
        player_ = stats;
    }

    PlayerStats getPlayerStats() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return player_;
    }

    bool registerNPC(const NPCProfile& profile) {
        if (profile.id.empty()) return false;

        std::lock_guard<std::mutex> lock(mutex_);
        npcs_[profile.id] = profile;
        return true;
    }

    bool selectNPC(const std::string& id) {
        std::lock_guard<std::mutex> lock(mutex_);

        if (npcs_.find(id) == npcs_.end()) {
            return false;
        }

        activeNPC_ = id;
        return true;
    }

    std::string activeNPC() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return activeNPC_;
    }

    bool changeTrust(const std::string& id, int amount) {
        std::lock_guard<std::mutex> lock(mutex_);

        NPCProfile* npc = findNPCLocked(id);
        if (!npc) return false;

        npc->trust = clampValue(npc->trust + amount, -100, 100);
        npc->knowsPlayer = true;
        return true;
    }

    bool changeFriendship(const std::string& id, int amount) {
        std::lock_guard<std::mutex> lock(mutex_);

        NPCProfile* npc = findNPCLocked(id);
        if (!npc) return false;

        npc->friendship =
            clampValue(npc->friendship + amount, 0, 100);

        npc->knowsPlayer = true;
        return true;
    }

    bool changeRespect(const std::string& id, int amount) {
        std::lock_guard<std::mutex> lock(mutex_);

        NPCProfile* npc = findNPCLocked(id);
        if (!npc) return false;

        npc->respect = clampValue(npc->respect + amount, 0, 100);
        return true;
    }

    std::string talk(const std::string& id, const std::string& input) {
        std::lock_guard<std::mutex> lock(mutex_);

        NPCProfile* npc = findNPCLocked(id);
        if (!npc) return "NPC not found.";

        npc->knowsPlayer = true;
        npc->familiarity =
            std::min(100.0f, npc->familiarity + 1.0f);

        const std::string answer = makeReply(*npc, input);

        addDialogueLocked(npc->displayName, answer);
        return answer;
    }

    bool requestFollow(const std::string& id) {
        std::lock_guard<std::mutex> lock(mutex_);

        if (!config_.allowFollowRequests) return false;

        NPCProfile* npc = findNPCLocked(id);
        if (!npc || !npc->canFollow) return false;

        if (npc->trust < 10 && npc->friendship < 20) {
            addDialogueLocked(
                npc->displayName,
                "Sorry, I don't know you well enough."
            );
            return false;
        }

        npc->following = true;

        addDialogueLocked(
            npc->displayName,
            "Alright, I'll come with you."
        );

        return true;
    }

    bool stopFollowing(const std::string& id) {
        std::lock_guard<std::mutex> lock(mutex_);

        NPCProfile* npc = findNPCLocked(id);
        if (!npc) return false;

        npc->following = false;

        addDialogueLocked(
            npc->displayName,
            "I'll stay here."
        );

        return true;
    }

    bool canOfferFriendlyHug(const std::string& id) const {
        std::lock_guard<std::mutex> lock(mutex_);

        auto it = npcs_.find(id);
        if (it == npcs_.end()) return false;

        const NPCProfile& npc = it->second;

        // Denise only, high friendship and trust.
        return npc.type == NPCType::Denise &&
               npc.friendship >= 80 &&
               npc.trust >= 50;
    }

    std::string requestFriendlyHug(const std::string& id) {
        std::lock_guard<std::mutex> lock(mutex_);

        NPCProfile* npc = findNPCLocked(id);
        if (!npc) return "NPC not found.";

        if (npc->type != NPCType::Denise) {
            return "This interaction is not available for this NPC.";
        }

        if (npc->friendship < 80 || npc->trust < 50) {
            return "Denise needs to know and trust CJ better first.";
        }

        // This only approves the interaction.
        // The real game animation must be connected through
        // a verified GTA SA Android animation interface.
        addDialogueLocked(
            npc->displayName,
            "Come here, CJ."
        );

        return "FRIENDLY_HUG_APPROVED";
    }

    std::string status(const std::string& id) const {
        std::lock_guard<std::mutex> lock(mutex_);

        auto it = npcs_.find(id);
        if (it == npcs_.end()) return "NPC not found.";

        const NPCProfile& npc = it->second;

        std::ostringstream out;
        out << npc.displayName
            << " | Trust: " << npc.trust
            << " | Friendship: " << npc.friendship
            << " | Respect: " << npc.respect
            << " | Relationship: " << relationshipText(npc)
            << " | Following: "
            << (npc.following ? "yes" : "no");

        return out.str();
    }

    std::vector<Dialogue> history() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return dialogueHistory_;
    }

    std::vector<NPCProfile> listNPCs() const {
        std::lock_guard<std::mutex> lock(mutex_);

        std::vector<NPCProfile> result;
        result.reserve(npcs_.size());

        for (const auto& entry : npcs_) {
            result.push_back(entry.second);
        }

        return result;
    }

    std::string executeCommand(
        const std::string& id,
        const std::string& command
    ) {
        const std::string cmd = lower(trim(command));

        if (cmd == "/durum") {
            return status(id);
        }

        if (cmd == "/takip") {
            return requestFollow(id)
                ? "NPC is now following."
                : "NPC refused or cannot follow.";
        }

        if (cmd == "/birak") {
            return stopFollowing(id)
                ? "NPC stopped following."
                : "NPC not found.";
        }

        if (cmd == "/saril") {
            return requestFriendlyHug(id);
        }

        if (cmd == "/arkadaslik") {
            changeFriendship(id, 5);
            return "Friendship increased.";
        }

        if (cmd == "/guven") {
            changeTrust(id, 5);
            return "Trust increased.";
        }

        if (cmd.rfind("/konus ", 0) == 0) {
            return talk(id, command.substr(7));
        }

        return "Unknown command.";
    }
};

static LivingCity g_livingCity;

LivingCity& Get() {
    return g_livingCity;
}

} // namespace LivingCityAI

// ------------------------------------------------------------
// C-compatible entry points for later plugin integration.
// These do not hook into the game by themselves.
// ------------------------------------------------------------

extern "C" {

const char* LivingCityAI_GetVersion() {
    return "0.1.0-prototype";
}

int LivingCityAI_IsEnabled() {
    return LivingCityAI::Get().getConfig().enabled ? 1 : 0;
}

int LivingCityAI_SetNPCTrust(const char* id, int amount) {
    if (!id) return 0;
    return LivingCityAI::Get().changeTrust(id, amount) ? 1 : 0;
}

int LivingCityAI_SetNPCFriendship(const char* id, int amount) {
    if (!id) return 0;
    return LivingCityAI::Get().changeFriendship(id, amount) ? 1 : 0;
}

}
