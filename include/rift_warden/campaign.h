#ifndef RIFT_WARDEN_CAMPAIGN_H
#define RIFT_WARDEN_CAMPAIGN_H

#include "rift_warden/fixed_duel.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RW_CAMPAIGN_ROOM_COUNT 7u
#define RW_CAMPAIGN_ALL_ROOMS_MASK ((uint8_t)((1u << RW_CAMPAIGN_ROOM_COUNT) - 1u))
#define RW_CAMPAIGN_HUB_ROOM UINT8_MAX
#define RW_CAMPAIGN_MAX_POTIONS 5u
#define RW_CAMPAIGN_MAX_UPGRADE_LEVEL 3u
#define RW_CAMPAIGN_POTION_HEAL 300u
#define RW_CAMPAIGN_REST_COST 20u

typedef enum RwRoomId {
    RW_ROOM_BELLFOUNDRY = 0,
    RW_ROOM_ASH_ORCHARD,
    RW_ROOM_DROWNED_GALLERY,
    RW_ROOM_TOLLKEEPERS_CAUSEWAY,
    RW_ROOM_KNOTTED_VOWS_CHAPEL,
    RW_ROOM_CROWNLESS_COURT,
    RW_ROOM_LAST_GATE
} RwRoomId;

typedef enum RwCampaignStatus {
    RW_CAMPAIGN_OK = 0,
    RW_CAMPAIGN_INVALID_ARGUMENT,
    RW_CAMPAIGN_INVALID_STATE,
    RW_CAMPAIGN_NOT_IN_HUB,
    RW_CAMPAIGN_NOT_IN_ROOM,
    RW_CAMPAIGN_ROOM_LOCKED,
    RW_CAMPAIGN_NOT_WON,
    RW_CAMPAIGN_ALREADY_CLEARED,
    RW_CAMPAIGN_INSUFFICIENT_FUNDS,
    RW_CAMPAIGN_SERVICE_NOT_VISITED,
    RW_CAMPAIGN_UPGRADE_MAXED,
    RW_CAMPAIGN_NO_POTIONS,
    RW_CAMPAIGN_NO_HEALTH_NEEDED,
    RW_CAMPAIGN_NO_HEALTH,
    RW_CAMPAIGN_CAPACITY_EXCEEDED,
    RW_CAMPAIGN_NO_CHANGE
} RwCampaignStatus;

typedef enum RwHubService {
    RW_HUB_GUIDE = 0,
    RW_HUB_BLACKSMITH,
    RW_HUB_MERCHANT,
    RW_HUB_ARCHIVE,
    RW_HUB_SERVICE_COUNT
} RwHubService;

typedef enum RwUpgradeKind {
    RW_UPGRADE_WEAPON = 0,
    RW_UPGRADE_ARMOR,
    RW_UPGRADE_POTION
} RwUpgradeKind;

typedef enum RwCampaignEvent {
    RW_CAMPAIGN_EVENT_NONE = 0,
    RW_CAMPAIGN_EVENT_INITIALIZED,
    RW_CAMPAIGN_EVENT_SERVICE_VISITED,
    RW_CAMPAIGN_EVENT_ROOM_ENTERED,
    RW_CAMPAIGN_EVENT_DUEL_STARTED,
    RW_CAMPAIGN_EVENT_DUEL_SYNCED,
    RW_CAMPAIGN_EVENT_POTION_USED,
    RW_CAMPAIGN_EVENT_ROOM_CLEARED,
    RW_CAMPAIGN_EVENT_RETURNED_HOME,
    RW_CAMPAIGN_EVENT_RESTED,
    RW_CAMPAIGN_EVENT_PURCHASED,
    RW_CAMPAIGN_EVENT_CAMPAIGN_COMPLETE
} RwCampaignEvent;

typedef struct RwRoomDefinition {
    const char *id;
    const char *title;
    const char *biome;
    const char *guardian;
    const char *objective;
    uint32_t coin_reward;
    uint32_t renown_reward;
} RwRoomDefinition;

typedef struct RwCampaignState {
    uint64_t event_sequence;
    uint32_t coins;
    uint32_t renown;
    uint32_t room_attempts[RW_CAMPAIGN_ROOM_COUNT];
    uint32_t room_victories[RW_CAMPAIGN_ROOM_COUNT];
    uint16_t health;
    uint16_t max_health;
    uint8_t unlocked_rooms_mask;
    uint8_t cleared_rooms_mask;
    uint8_t sigils_mask;
    uint8_t current_room;
    uint8_t in_hub;
    uint8_t room_active;
    uint8_t campaign_complete;
    uint8_t weapon_level;
    uint8_t armor_level;
    uint8_t potions;
    uint8_t services_visited_mask;
    uint8_t last_event;
    uint8_t reserved[3];
} RwCampaignState;

RwCampaignStatus rw_campaign_init(RwCampaignState *campaign);
RwCampaignStatus rw_campaign_validate(const RwCampaignState *campaign);
const RwRoomDefinition *rw_campaign_room_definition(RwRoomId room);
RwCampaignStatus rw_campaign_open_service(RwCampaignState *campaign, RwHubService service);
RwCampaignStatus rw_campaign_enter_room(RwCampaignState *campaign, RwRoomId room);
RwCampaignStatus rw_campaign_start_duel(RwCampaignState *campaign, RwState *duel);
RwCampaignStatus rw_campaign_sync_duel(RwCampaignState *campaign, const RwState *duel);
RwCampaignStatus rw_campaign_use_potion(RwCampaignState *campaign, RwState *duel, uint32_t *health_restored);
RwCampaignStatus rw_campaign_report_duel(RwCampaignState *campaign, const RwState *duel);
RwCampaignStatus rw_campaign_return_to_hub(RwCampaignState *campaign);
RwCampaignStatus rw_campaign_rest(RwCampaignState *campaign);
RwCampaignStatus rw_campaign_purchase_upgrade(RwCampaignState *campaign, RwUpgradeKind upgrade);
RwConfig rw_campaign_duel_config(const RwCampaignState *campaign);
uint64_t rw_campaign_state_hash(const RwCampaignState *campaign);
const char *rw_campaign_status_name(RwCampaignStatus status);

#ifdef __cplusplus
}
#endif
#endif
