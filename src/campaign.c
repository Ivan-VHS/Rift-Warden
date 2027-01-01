#include "rift_warden/campaign.h"

#include <limits.h>
#include <string.h>

static const RwRoomDefinition rw_rooms[RW_CAMPAIGN_ROOM_COUNT] = {
    { "bellfoundry", "Bellfoundry Steps", "Bronze, slate and furnace light", "The Bell-Ringer", "Read the bell tell, parry cleanly and earn the first seal.", 100u, 100u },
    { "ash_orchard", "Ash Orchard", "Cinderwood and red leaves", "The Ash Matron", "Answer a delayed sweep with a measured Pivot.", 125u, 125u },
    { "drowned_gallery", "Drowned Gallery", "Flooded marble and cold glass", "The Drowned Knight", "Read the echo tell and hold your timing under pressure.", 150u, 150u },
    { "tollkeepers_causeway", "Tollkeeper's Causeway", "Mossy bridge above a black river", "The Tollkeeper", "Refuse the false opening; punish the honest recovery.", 175u, 175u },
    { "knotted_vows_chapel", "Chapel of Knotted Vows", "Wax, ash and broken stained glass", "The Vow-Eater", "Break the chained guard with perfect defence and a counter.", 200u, 200u },
    { "crownless_court", "Crownless Court", "Storm-worn royal hall", "The Crownless Regent", "Survive the three-part measure and claim the sixth seal.", 225u, 225u },
    { "last_gate", "The Last Gate", "The unfinished cathedral at the Rift", "RIFT WARDEN", "Defeat the Keeper of the Unfinished Gate and close the breach.", 400u, 500u }
};

static uint8_t room_bit(RwRoomId room)
{
    return (uint8_t)(1u << (unsigned)room);
}

static void set_event(RwCampaignState *campaign, RwCampaignEvent event)
{
    campaign->last_event = (uint8_t)event;
    if (campaign->event_sequence != UINT64_MAX) ++campaign->event_sequence;
}

static int add_u32(uint32_t left, uint32_t right, uint32_t *out)
{
    if (out == NULL || UINT32_MAX - left < right) return 0;
    *out = left + right;
    return 1;
}

RwCampaignStatus rw_campaign_init(RwCampaignState *campaign)
{
    if (campaign == NULL) return RW_CAMPAIGN_INVALID_ARGUMENT;
    memset(campaign, 0, sizeof(*campaign));
    campaign->coins = 80u;
    campaign->health = RW_MAX_HEALTH;
    campaign->max_health = RW_MAX_HEALTH;
    campaign->unlocked_rooms_mask = room_bit(RW_ROOM_BELLFOUNDRY);
    campaign->current_room = RW_CAMPAIGN_HUB_ROOM;
    campaign->in_hub = 1u;
    campaign->potions = 1u;
    set_event(campaign, RW_CAMPAIGN_EVENT_INITIALIZED);
    return RW_CAMPAIGN_OK;
}

RwCampaignStatus rw_campaign_validate(const RwCampaignState *campaign)
{
    unsigned i;
    if (campaign == NULL || campaign->max_health != RW_MAX_HEALTH ||
        campaign->health > campaign->max_health || campaign->potions > RW_CAMPAIGN_MAX_POTIONS ||
        campaign->weapon_level > RW_CAMPAIGN_MAX_UPGRADE_LEVEL ||
        campaign->armor_level > RW_CAMPAIGN_MAX_UPGRADE_LEVEL ||
        campaign->in_hub > 1u || campaign->room_active > 1u ||
        campaign->campaign_complete > 1u ||
        (campaign->unlocked_rooms_mask & (uint8_t)~RW_CAMPAIGN_ALL_ROOMS_MASK) != 0u ||
        (campaign->cleared_rooms_mask & (uint8_t)~RW_CAMPAIGN_ALL_ROOMS_MASK) != 0u ||
        (campaign->sigils_mask & (uint8_t)~RW_CAMPAIGN_ALL_ROOMS_MASK) != 0u ||
        (campaign->cleared_rooms_mask & (uint8_t)~campaign->unlocked_rooms_mask) != 0u ||
        campaign->sigils_mask != campaign->cleared_rooms_mask ||
        (campaign->unlocked_rooms_mask & room_bit(RW_ROOM_BELLFOUNDRY)) == 0u ||
        (campaign->services_visited_mask & (uint8_t)~((1u << RW_HUB_SERVICE_COUNT) - 1u)) != 0u ||
        campaign->last_event > RW_CAMPAIGN_EVENT_CAMPAIGN_COMPLETE ||
        campaign->reserved[0] != 0u || campaign->reserved[1] != 0u || campaign->reserved[2] != 0u) {
        return RW_CAMPAIGN_INVALID_STATE;
    }
    if ((campaign->in_hub != 0u && (campaign->room_active != 0u || campaign->current_room != RW_CAMPAIGN_HUB_ROOM)) ||
        (campaign->in_hub == 0u && campaign->current_room >= RW_CAMPAIGN_ROOM_COUNT)) {
        return RW_CAMPAIGN_INVALID_STATE;
    }
    for (i = 1u; i < RW_CAMPAIGN_ROOM_COUNT; ++i) {
        const uint8_t bit = (uint8_t)(1u << i);
        const uint8_t previous = (uint8_t)(1u << (i - 1u));
        if ((campaign->unlocked_rooms_mask & bit) != 0u &&
            (campaign->cleared_rooms_mask & previous) == 0u) return RW_CAMPAIGN_INVALID_STATE;
    }
    if ((campaign->campaign_complete != 0u) !=
        (campaign->cleared_rooms_mask == RW_CAMPAIGN_ALL_ROOMS_MASK)) return RW_CAMPAIGN_INVALID_STATE;
    return RW_CAMPAIGN_OK;
}

const RwRoomDefinition *rw_campaign_room_definition(RwRoomId room)
{
    if ((unsigned)room >= RW_CAMPAIGN_ROOM_COUNT) return NULL;
    return &rw_rooms[(unsigned)room];
}

RwCampaignStatus rw_campaign_open_service(RwCampaignState *campaign, RwHubService service)
{
    if (rw_campaign_validate(campaign) != RW_CAMPAIGN_OK || (unsigned)service >= RW_HUB_SERVICE_COUNT)
        return RW_CAMPAIGN_INVALID_ARGUMENT;
    if (campaign->in_hub == 0u) return RW_CAMPAIGN_NOT_IN_HUB;
    campaign->services_visited_mask |= (uint8_t)(1u << (unsigned)service);
    set_event(campaign, RW_CAMPAIGN_EVENT_SERVICE_VISITED);
    return RW_CAMPAIGN_OK;
}

RwCampaignStatus rw_campaign_enter_room(RwCampaignState *campaign, RwRoomId room)
{
    uint8_t bit;
    if (rw_campaign_validate(campaign) != RW_CAMPAIGN_OK || (unsigned)room >= RW_CAMPAIGN_ROOM_COUNT)
        return RW_CAMPAIGN_INVALID_ARGUMENT;
    bit = room_bit(room);
    if (campaign->in_hub == 0u || campaign->room_active != 0u) return RW_CAMPAIGN_NOT_IN_HUB;
    if ((campaign->unlocked_rooms_mask & bit) == 0u) return RW_CAMPAIGN_ROOM_LOCKED;
    if (campaign->room_attempts[(unsigned)room] == UINT32_MAX) return RW_CAMPAIGN_CAPACITY_EXCEEDED;
    campaign->current_room = (uint8_t)room;
    campaign->in_hub = 0u;
    campaign->room_active = 1u;
    ++campaign->room_attempts[(unsigned)room];
    set_event(campaign, RW_CAMPAIGN_EVENT_ROOM_ENTERED);
    return RW_CAMPAIGN_OK;
}

RwConfig rw_campaign_duel_config(const RwCampaignState *campaign)
{
    RwConfig config = rw_default_config();
    if (rw_campaign_validate(campaign) != RW_CAMPAIGN_OK || campaign->current_room >= RW_CAMPAIGN_ROOM_COUNT)
        return config;
    config.boss_max_health = 760u + (uint32_t)campaign->current_room * 40u;
    config.player_damage_permille = (uint16_t)(1000u + (uint16_t)campaign->weapon_level * 125u);
    config.incoming_damage_reduction_permille = (uint16_t)((uint16_t)campaign->armor_level * 75u);
    return config;
}

RwCampaignStatus rw_campaign_start_duel(RwCampaignState *campaign, RwState *duel)
{
    RwConfig config;
    if (campaign == NULL || duel == NULL) return RW_CAMPAIGN_INVALID_ARGUMENT;
    if (rw_campaign_validate(campaign) != RW_CAMPAIGN_OK) return RW_CAMPAIGN_INVALID_STATE;
    if (campaign->room_active == 0u || campaign->in_hub != 0u) return RW_CAMPAIGN_NOT_IN_ROOM;
    if (campaign->health == 0u) return RW_CAMPAIGN_NO_HEALTH;
    config = rw_campaign_duel_config(campaign);
    if (rw_init(duel, &config) != RW_OK) return RW_CAMPAIGN_INVALID_STATE;
    duel->player_health = campaign->health;
    if (rw_validate_state(duel) != RW_OK) return RW_CAMPAIGN_INVALID_STATE;
    set_event(campaign, RW_CAMPAIGN_EVENT_DUEL_STARTED);
    return RW_CAMPAIGN_OK;
}

RwCampaignStatus rw_campaign_sync_duel(RwCampaignState *campaign, const RwState *duel)
{
    if (campaign == NULL || duel == NULL) return RW_CAMPAIGN_INVALID_ARGUMENT;
    if (rw_campaign_validate(campaign) != RW_CAMPAIGN_OK || rw_validate_state(duel) != RW_OK)
        return RW_CAMPAIGN_INVALID_STATE;
    if (campaign->room_active == 0u || campaign->in_hub != 0u) return RW_CAMPAIGN_NOT_IN_ROOM;
    if (duel->player_max_health != campaign->max_health) return RW_CAMPAIGN_INVALID_STATE;
    campaign->health = (uint16_t)duel->player_health;
    set_event(campaign, RW_CAMPAIGN_EVENT_DUEL_SYNCED);
    return RW_CAMPAIGN_OK;
}

RwCampaignStatus rw_campaign_use_potion(RwCampaignState *campaign, RwState *duel, uint32_t *health_restored)
{
    uint32_t amount;
    if (health_restored != NULL) *health_restored = 0u;
    if (campaign == NULL || duel == NULL) return RW_CAMPAIGN_INVALID_ARGUMENT;
    if (rw_campaign_validate(campaign) != RW_CAMPAIGN_OK || rw_validate_state(duel) != RW_OK)
        return RW_CAMPAIGN_INVALID_STATE;
    if (campaign->room_active == 0u || campaign->in_hub != 0u) return RW_CAMPAIGN_NOT_IN_ROOM;
    if (duel->player_max_health != campaign->max_health) return RW_CAMPAIGN_INVALID_STATE;
    if (duel->player_health >= duel->player_max_health) return RW_CAMPAIGN_NO_HEALTH_NEEDED;
    if (campaign->potions == 0u) return RW_CAMPAIGN_NO_POTIONS;
    amount = RW_CAMPAIGN_POTION_HEAL;
    if (amount > duel->player_max_health - duel->player_health)
        amount = duel->player_max_health - duel->player_health;
    duel->player_health += amount;
    campaign->health = (uint16_t)duel->player_health;
    --campaign->potions;
    if (health_restored != NULL) *health_restored = amount;
    set_event(campaign, RW_CAMPAIGN_EVENT_POTION_USED);
    return RW_CAMPAIGN_OK;
}

RwCampaignStatus rw_campaign_report_duel(RwCampaignState *campaign, const RwState *duel)
{
    uint32_t coins;
    uint32_t renown;
    uint32_t wins;
    RwRoomId room;
    const RwRoomDefinition *definition;
    uint8_t bit;
    if (campaign == NULL || duel == NULL) return RW_CAMPAIGN_INVALID_ARGUMENT;
    if (rw_campaign_validate(campaign) != RW_CAMPAIGN_OK || rw_validate_state(duel) != RW_OK)
        return RW_CAMPAIGN_INVALID_STATE;
    if (campaign->room_active == 0u || campaign->in_hub != 0u) return RW_CAMPAIGN_NOT_IN_ROOM;
    if (duel->player_max_health != campaign->max_health) return RW_CAMPAIGN_INVALID_STATE;
    if (duel->boss_mode != RW_BOSS_DEFEATED || duel->boss_health != 0u || duel->player_health == 0u)
        return RW_CAMPAIGN_NOT_WON;
    room = (RwRoomId)campaign->current_room;
    bit = room_bit(room);
    if ((campaign->cleared_rooms_mask & bit) != 0u) {
        if (!add_u32(campaign->room_victories[(unsigned)room], 1u, &wins))
            return RW_CAMPAIGN_CAPACITY_EXCEEDED;
        campaign->health = (uint16_t)duel->player_health;
        campaign->room_victories[(unsigned)room] = wins;
        campaign->room_active = 0u;
        set_event(campaign, RW_CAMPAIGN_EVENT_DUEL_SYNCED);
        return RW_CAMPAIGN_ALREADY_CLEARED;
    }
    definition = &rw_rooms[(unsigned)room];
    if (!add_u32(campaign->coins, definition->coin_reward, &coins) ||
        !add_u32(campaign->renown, definition->renown_reward, &renown) ||
        !add_u32(campaign->room_victories[(unsigned)room], 1u, &wins))
        return RW_CAMPAIGN_CAPACITY_EXCEEDED;
    campaign->health = (uint16_t)duel->player_health;
    campaign->coins = coins;
    campaign->renown = renown;
    campaign->room_victories[(unsigned)room] = wins;
    campaign->cleared_rooms_mask |= bit;
    campaign->sigils_mask |= bit;
    campaign->room_active = 0u;
    if ((unsigned)room + 1u < RW_CAMPAIGN_ROOM_COUNT)
        campaign->unlocked_rooms_mask |= (uint8_t)(1u << ((unsigned)room + 1u));
    if (campaign->cleared_rooms_mask == RW_CAMPAIGN_ALL_ROOMS_MASK) {
        campaign->campaign_complete = 1u;
        set_event(campaign, RW_CAMPAIGN_EVENT_CAMPAIGN_COMPLETE);
    } else set_event(campaign, RW_CAMPAIGN_EVENT_ROOM_CLEARED);
    return RW_CAMPAIGN_OK;
}

RwCampaignStatus rw_campaign_return_to_hub(RwCampaignState *campaign)
{
    if (rw_campaign_validate(campaign) != RW_CAMPAIGN_OK) return RW_CAMPAIGN_INVALID_STATE;
    if (campaign->in_hub != 0u) return RW_CAMPAIGN_NO_CHANGE;
    campaign->room_active = 0u;
    campaign->in_hub = 1u;
    campaign->current_room = RW_CAMPAIGN_HUB_ROOM;
    set_event(campaign, RW_CAMPAIGN_EVENT_RETURNED_HOME);
    return RW_CAMPAIGN_OK;
}

RwCampaignStatus rw_campaign_rest(RwCampaignState *campaign)
{
    if (rw_campaign_validate(campaign) != RW_CAMPAIGN_OK) return RW_CAMPAIGN_INVALID_STATE;
    if (campaign->in_hub == 0u) return RW_CAMPAIGN_NOT_IN_HUB;
    if (campaign->health == campaign->max_health) return RW_CAMPAIGN_NO_CHANGE;
    if (campaign->coins < RW_CAMPAIGN_REST_COST) return RW_CAMPAIGN_INSUFFICIENT_FUNDS;
    campaign->coins -= RW_CAMPAIGN_REST_COST;
    campaign->health = campaign->max_health;
    set_event(campaign, RW_CAMPAIGN_EVENT_RESTED);
    return RW_CAMPAIGN_OK;
}

RwCampaignStatus rw_campaign_purchase_upgrade(RwCampaignState *campaign, RwUpgradeKind upgrade)
{
    uint32_t cost;
    if (rw_campaign_validate(campaign) != RW_CAMPAIGN_OK || (unsigned)upgrade > RW_UPGRADE_POTION)
        return RW_CAMPAIGN_INVALID_ARGUMENT;
    if (campaign->in_hub == 0u) return RW_CAMPAIGN_NOT_IN_HUB;
    if (upgrade == RW_UPGRADE_POTION) {
        if ((campaign->services_visited_mask & (uint8_t)(1u << RW_HUB_MERCHANT)) == 0u)
            return RW_CAMPAIGN_SERVICE_NOT_VISITED;
        if (campaign->potions >= RW_CAMPAIGN_MAX_POTIONS) return RW_CAMPAIGN_UPGRADE_MAXED;
        cost = 30u;
        if (campaign->coins < cost) return RW_CAMPAIGN_INSUFFICIENT_FUNDS;
        campaign->coins -= cost; ++campaign->potions;
    } else {
        if ((campaign->services_visited_mask & (uint8_t)(1u << RW_HUB_BLACKSMITH)) == 0u)
            return RW_CAMPAIGN_SERVICE_NOT_VISITED;
        if (upgrade == RW_UPGRADE_WEAPON) {
            if (campaign->weapon_level >= RW_CAMPAIGN_MAX_UPGRADE_LEVEL) return RW_CAMPAIGN_UPGRADE_MAXED;
            cost = 75u + (uint32_t)campaign->weapon_level * 60u;
            if (campaign->coins < cost) return RW_CAMPAIGN_INSUFFICIENT_FUNDS;
            campaign->coins -= cost; ++campaign->weapon_level;
        } else {
            if (campaign->armor_level >= RW_CAMPAIGN_MAX_UPGRADE_LEVEL) return RW_CAMPAIGN_UPGRADE_MAXED;
            cost = 65u + (uint32_t)campaign->armor_level * 55u;
            if (campaign->coins < cost) return RW_CAMPAIGN_INSUFFICIENT_FUNDS;
            campaign->coins -= cost; ++campaign->armor_level;
        }
    }
    set_event(campaign, RW_CAMPAIGN_EVENT_PURCHASED);
    return RW_CAMPAIGN_OK;
}

static uint64_t hash_byte(uint64_t hash, uint8_t value)
{
    return (hash ^ (uint64_t)value) * UINT64_C(1099511628211);
}

static uint64_t hash_u32(uint64_t hash, uint32_t value)
{
    unsigned shift;
    for (shift = 0u; shift < 32u; shift += 8u) hash = hash_byte(hash, (uint8_t)(value >> shift));
    return hash;
}

static uint64_t hash_u64(uint64_t hash, uint64_t value)
{
    unsigned shift;
    for (shift = 0u; shift < 64u; shift += 8u) hash = hash_byte(hash, (uint8_t)(value >> shift));
    return hash;
}

uint64_t rw_campaign_state_hash(const RwCampaignState *campaign)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    unsigned i;
    if (campaign == NULL) return 0u;
    hash = hash_u64(hash, campaign->event_sequence);
    hash = hash_u32(hash, campaign->coins);
    hash = hash_u32(hash, campaign->renown);
    hash = hash_byte(hash, (uint8_t)campaign->health);
    hash = hash_byte(hash, (uint8_t)(campaign->health >> 8u));
    hash = hash_byte(hash, (uint8_t)campaign->max_health);
    hash = hash_byte(hash, (uint8_t)(campaign->max_health >> 8u));
    hash = hash_byte(hash, campaign->unlocked_rooms_mask);
    hash = hash_byte(hash, campaign->cleared_rooms_mask);
    hash = hash_byte(hash, campaign->sigils_mask);
    hash = hash_byte(hash, campaign->current_room);
    hash = hash_byte(hash, campaign->in_hub);
    hash = hash_byte(hash, campaign->room_active);
    hash = hash_byte(hash, campaign->campaign_complete);
    hash = hash_byte(hash, campaign->weapon_level);
    hash = hash_byte(hash, campaign->armor_level);
    hash = hash_byte(hash, campaign->potions);
    hash = hash_byte(hash, campaign->services_visited_mask);
    hash = hash_byte(hash, campaign->last_event);
    for (i = 0u; i < RW_CAMPAIGN_ROOM_COUNT; ++i) {
        hash = hash_u32(hash, campaign->room_attempts[i]);
        hash = hash_u32(hash, campaign->room_victories[i]);
    }
    return hash;
}

const char *rw_campaign_status_name(RwCampaignStatus status)
{
    switch (status) {
    case RW_CAMPAIGN_OK: return "ok";
    case RW_CAMPAIGN_INVALID_ARGUMENT: return "invalid argument";
    case RW_CAMPAIGN_INVALID_STATE: return "invalid campaign state";
    case RW_CAMPAIGN_NOT_IN_HUB: return "not in home hub";
    case RW_CAMPAIGN_NOT_IN_ROOM: return "no active room";
    case RW_CAMPAIGN_ROOM_LOCKED: return "room is locked";
    case RW_CAMPAIGN_NOT_WON: return "duel not won";
    case RW_CAMPAIGN_ALREADY_CLEARED: return "room already cleared";
    case RW_CAMPAIGN_INSUFFICIENT_FUNDS: return "insufficient coins";
    case RW_CAMPAIGN_SERVICE_NOT_VISITED: return "visit the service first";
    case RW_CAMPAIGN_UPGRADE_MAXED: return "upgrade already at maximum";
    case RW_CAMPAIGN_NO_POTIONS: return "no potions available";
    case RW_CAMPAIGN_NO_HEALTH_NEEDED: return "health is already full";
    case RW_CAMPAIGN_NO_HEALTH: return "rest at the home hub first";
    case RW_CAMPAIGN_CAPACITY_EXCEEDED: return "campaign counter capacity exceeded";
    case RW_CAMPAIGN_NO_CHANGE: return "no change required";
    default: return "unknown campaign status";
    }
}
