#include "rift_warden/campaign.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void defeat_current_boss(RwState *duel)
{
    assert(duel != NULL);
    duel->boss_health = 0u;
    duel->boss_mode = RW_BOSS_DEFEATED;
    duel->defeated = 1u;
    duel->event_mask |= RW_EVENT_BOSS_DEFEATED;
    assert(rw_validate_state(duel) == RW_OK);
}

static void test_initial_hub_and_unlocks(void)
{
    RwCampaignState campaign;
    assert(rw_campaign_init(&campaign) == RW_CAMPAIGN_OK);
    assert(rw_campaign_validate(&campaign) == RW_CAMPAIGN_OK);
    assert(campaign.in_hub == 1u);
    assert(campaign.current_room == RW_CAMPAIGN_HUB_ROOM);
    assert(campaign.unlocked_rooms_mask == 1u);
    assert(rw_campaign_enter_room(&campaign, RW_ROOM_LAST_GATE) == RW_CAMPAIGN_ROOM_LOCKED);
    assert(rw_campaign_enter_room(&campaign, (RwRoomId)255) == RW_CAMPAIGN_INVALID_ARGUMENT);
    assert(rw_campaign_enter_room(&campaign, RW_ROOM_BELLFOUNDRY) == RW_CAMPAIGN_OK);
    assert(rw_campaign_enter_room(&campaign, RW_ROOM_ASH_ORCHARD) == RW_CAMPAIGN_NOT_IN_HUB);
}

static void test_hub_services_upgrades_and_duel_modifiers(void)
{
    RwCampaignState campaign;
    RwState duel;
    RwConfig config;
    uint32_t healed = 0u;
    assert(rw_campaign_init(&campaign) == RW_CAMPAIGN_OK);
    assert(rw_campaign_open_service(&campaign, RW_HUB_BLACKSMITH) == RW_CAMPAIGN_OK);
    assert(rw_campaign_open_service(&campaign, RW_HUB_MERCHANT) == RW_CAMPAIGN_OK);
    assert(rw_campaign_enter_room(&campaign, RW_ROOM_BELLFOUNDRY) == RW_CAMPAIGN_OK);
    assert(rw_campaign_start_duel(&campaign, &duel) == RW_CAMPAIGN_OK);
    duel.player_health = 400u;
    assert(rw_campaign_sync_duel(&campaign, &duel) == RW_CAMPAIGN_OK);
    assert(rw_campaign_use_potion(&campaign, &duel, &healed) == RW_CAMPAIGN_OK);
    assert(healed == 300u);
    assert(duel.player_health == 700u);
    defeat_current_boss(&duel);
    assert(rw_campaign_report_duel(&campaign, &duel) == RW_CAMPAIGN_OK);
    assert(campaign.coins == 180u);
    assert(rw_campaign_return_to_hub(&campaign) == RW_CAMPAIGN_OK);
    assert(rw_campaign_purchase_upgrade(&campaign, RW_UPGRADE_WEAPON) == RW_CAMPAIGN_OK);
    assert(rw_campaign_purchase_upgrade(&campaign, RW_UPGRADE_ARMOR) == RW_CAMPAIGN_OK);
    assert(rw_campaign_purchase_upgrade(&campaign, RW_UPGRADE_POTION) == RW_CAMPAIGN_OK);
    assert(campaign.weapon_level == 1u && campaign.armor_level == 1u && campaign.potions == 1u);
    assert(rw_campaign_enter_room(&campaign, RW_ROOM_ASH_ORCHARD) == RW_CAMPAIGN_OK);
    config = rw_campaign_duel_config(&campaign);
    assert(config.player_damage_permille == 1125u);
    assert(config.incoming_damage_reduction_permille == 75u);
    assert(config.boss_max_health == 800u);
    assert(rw_campaign_start_duel(&campaign, &duel) == RW_CAMPAIGN_OK);
    duel.player_health = 350u;
    assert(rw_campaign_sync_duel(&campaign, &duel) == RW_CAMPAIGN_OK);
    assert(rw_campaign_use_potion(&campaign, &duel, &healed) == RW_CAMPAIGN_OK);
    assert(healed == 300u && duel.player_health == 650u);
    defeat_current_boss(&duel);
    assert(rw_campaign_report_duel(&campaign, &duel) == RW_CAMPAIGN_OK);
    assert(rw_campaign_return_to_hub(&campaign) == RW_CAMPAIGN_OK);
    assert(rw_campaign_rest(&campaign) == RW_CAMPAIGN_OK);
    assert(campaign.health == campaign.max_health);
}

static void test_weapon_and_armour_change_combat_damage(void)
{
    RwConfig plain = rw_default_config();
    RwConfig upgraded = rw_default_config();
    RwState plain_duel;
    RwState upgraded_duel;
    const uint32_t initial_boss_health = 500u;

    upgraded.player_damage_permille = 1125u;
    upgraded.incoming_damage_reduction_permille = 75u;
    assert(rw_config_validate(&plain) == RW_OK);
    assert(rw_config_validate(&upgraded) == RW_OK);

    assert(rw_init(&plain_duel, &plain) == RW_OK);
    assert(rw_init(&upgraded_duel, &upgraded) == RW_OK);
    plain_duel.boss_health = initial_boss_health;
    upgraded_duel.boss_health = initial_boss_health;
    plain_duel.boss_mode = RW_BOSS_STAGGERED;
    upgraded_duel.boss_mode = RW_BOSS_STAGGERED;
    plain_duel.strike_pending = 1u;
    upgraded_duel.strike_pending = 1u;
    plain_duel.player_strike_ticks = 1u;
    upgraded_duel.player_strike_ticks = 1u;

    assert(rw_step(&plain_duel, &plain) == RW_OK);
    assert(rw_step(&upgraded_duel, &upgraded) == RW_OK);
    assert(initial_boss_health - plain_duel.boss_health == 80u);
    assert(initial_boss_health - upgraded_duel.boss_health == 90u);

    assert(rw_init(&plain_duel, &plain) == RW_OK);
    assert(rw_init(&upgraded_duel, &upgraded) == RW_OK);
    plain_duel.boss_attack = RW_ATTACK_BELL_STRIKE;
    upgraded_duel.boss_attack = RW_ATTACK_BELL_STRIKE;
    plain_duel.boss_attack_shape = RW_ATTACK_SHAPE_HIGH;
    upgraded_duel.boss_attack_shape = RW_ATTACK_SHAPE_HIGH;
    plain_duel.boss_mode = RW_BOSS_TELEGRAPH;
    upgraded_duel.boss_mode = RW_BOSS_TELEGRAPH;
    plain_duel.telegraph_remaining = 1u;
    upgraded_duel.telegraph_remaining = 1u;

    assert(rw_step(&plain_duel, &plain) == RW_OK);
    assert(rw_step(&upgraded_duel, &upgraded) == RW_OK);
    assert(plain_duel.player_health == 875u);
    assert(upgraded_duel.player_health == 885u);
}

static void test_seven_room_campaign_completion(void)
{
    RwCampaignState campaign;
    RwState duel;
    unsigned room;
    assert(rw_campaign_init(&campaign) == RW_CAMPAIGN_OK);
    for (room = 0u; room < RW_CAMPAIGN_ROOM_COUNT; ++room) {
        if (campaign.in_hub == 0u) assert(rw_campaign_return_to_hub(&campaign) == RW_CAMPAIGN_OK);
        assert(rw_campaign_enter_room(&campaign, (RwRoomId)room) == RW_CAMPAIGN_OK);
        assert(rw_campaign_start_duel(&campaign, &duel) == RW_CAMPAIGN_OK);
        defeat_current_boss(&duel);
        assert(rw_campaign_report_duel(&campaign, &duel) == RW_CAMPAIGN_OK);
        assert((campaign.cleared_rooms_mask & (uint8_t)(1u << room)) != 0u);
    }
    assert(campaign.campaign_complete == 1u);
    assert(campaign.cleared_rooms_mask == RW_CAMPAIGN_ALL_ROOMS_MASK);
    assert(campaign.sigils_mask == RW_CAMPAIGN_ALL_ROOMS_MASK);
    assert(rw_campaign_validate(&campaign) == RW_CAMPAIGN_OK);
    assert(rw_campaign_return_to_hub(&campaign) == RW_CAMPAIGN_OK);
    assert(campaign.in_hub == 1u);
}

static void test_duplicate_clear_does_not_pay_twice(void)
{
    RwCampaignState campaign;
    RwState duel;
    uint32_t coins;
    assert(rw_campaign_init(&campaign) == RW_CAMPAIGN_OK);
    assert(rw_campaign_enter_room(&campaign, RW_ROOM_BELLFOUNDRY) == RW_CAMPAIGN_OK);
    assert(rw_campaign_start_duel(&campaign, &duel) == RW_CAMPAIGN_OK);
    defeat_current_boss(&duel);
    assert(rw_campaign_report_duel(&campaign, &duel) == RW_CAMPAIGN_OK);
    coins = campaign.coins;
    assert(rw_campaign_return_to_hub(&campaign) == RW_CAMPAIGN_OK);
    assert(rw_campaign_enter_room(&campaign, RW_ROOM_BELLFOUNDRY) == RW_CAMPAIGN_OK);
    assert(rw_campaign_start_duel(&campaign, &duel) == RW_CAMPAIGN_OK);
    defeat_current_boss(&duel);
    assert(rw_campaign_report_duel(&campaign, &duel) == RW_CAMPAIGN_ALREADY_CLEARED);
    assert(campaign.coins == coins);
    assert(campaign.room_active == 0u);
    assert(campaign.room_victories[RW_ROOM_BELLFOUNDRY] == 2u);
    assert(campaign.room_attempts[RW_ROOM_BELLFOUNDRY] == 2u);
}

int main(void)
{
    test_initial_hub_and_unlocks();
    test_hub_services_upgrades_and_duel_modifiers();
    test_weapon_and_armour_change_combat_damage();
    test_seven_room_campaign_completion();
    test_duplicate_clear_does_not_pay_twice();
    puts("Rift Warden campaign tests passed.");
    return 0;
}
