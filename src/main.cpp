#pragma once
#include <Geode/Geode.hpp>
#include <vector>
#include <string>

using namespace geode::prelude;

struct OptItem { std::string id; std::string name; bool defVal = false; };
struct StatItem { std::string name; std::string id; ccColor3B col; };

struct M7Live {
    int deaths = 0, clicks = 0, frames = 0;
    float fps = 60.f, fpsTimer = 0.f, timeSec = 0.f, bestPct = 0.f;
    std::vector<CCRect> trail;
};

inline M7Live g_live;

inline bool m7B(std::string const& k, bool d = false) { return Mod::get()->getSavedValue<bool>(k, d); }
inline void m7SetB(std::string const& k, bool v) { Mod::get()->setSavedValue<bool>(k, v); }
inline float m7Spd() { return Mod::get()->getSavedValue<float>("gp_spd", 1.f); }
inline void m7SetSpd(float v) { Mod::get()->setSavedValue<float>("gp_spd", v); }
inline int m7Theme() { return Mod::get()->getSavedValue<int>("ui_theme", 0); }
inline void m7SetTheme(int t) { Mod::get()->setSavedValue<int>("ui_theme", t); }
inline int m7Opacity() { return Mod::get()->getSavedValue<int>("ui_opacity", 175); }
inline void m7SetOpacity(int o) { Mod::get()->setSavedValue<int>("ui_opacity", o); }
inline std::string m7BgImg() { return Mod::get()->getSavedValue<std::string>("ui_bg_img", ""); }
inline void m7SetBgImg(std::string const& p) { Mod::get()->setSavedValue<std::string>("ui_bg_img", p); }

inline void m7ModStat(std::string const& id, int delta) {
    if (auto gsm = GameStatsManager::sharedState()) {
        int next = std::max(0, gsm->getStat(id.c_str()) + delta);
        gsm->setStat(id.c_str(), next);
        if (auto gm = GameManager::sharedState()) gm->save(true);
        FMODAudioEngine::sharedEngine()->playEffect("buyItem01.ogg");
        Notification::create(fmt::format("New value: {}", next), NotificationIcon::Success)->show();
    }
}

inline std::vector<StatItem> const& m7AllStats() {
    static const std::vector<StatItem> list = {
        {"Mana Orbs", "14", {0, 235, 255}},
        {"Diamonds", "13", {110, 245, 255}},
        {"Moons", "28", {150, 190, 255}},
        {"Stars", "6", {255, 230, 60}},
        {"User Coins", "12", {225, 225, 225}},
        {"Secret Coins", "8", {255, 205, 50}},
        {"Demons", "5", {255, 90, 90}},
        {"Total Jumps", "1", {160, 255, 160}},
        {"Total Attempts", "2", {255, 190, 120}},
        {"Completed Levels", "3", {120, 255, 180}},
        {"Online Levels", "4", {120, 220, 255}},
        {"Liked Levels", "10", {255, 150, 200}},
        {"Rated Levels", "11", {255, 220, 110}},
        {"Players Destroyed", "9", {255, 110, 110}},
        {"Fire Shards", "16", {255, 110, 60}},
        {"Ice Shards", "17", {100, 220, 255}},
        {"Poison Shards", "18", {110, 255, 110}},
        {"Shadow Shards", "19", {180, 110, 255}},
        {"Lava Shards", "20", {255, 80, 50}},
        {"Earth Shards", "23", {160, 220, 100}},
        {"Blood Shards", "24", {230, 50, 70}},
        {"Metal Shards", "25", {190, 200, 215}},
        {"Light Shards", "26", {255, 250, 170}},
        {"Soul Shards", "27", {140, 255, 230}},
        {"Bonus Shards", "21", {255, 215, 90}},
        {"Diamond Shards", "29", {130, 245, 255}}
    };
    return list;
}

inline std::vector<OptItem> const& m7Options(int tab) {
    static const std::vector<OptItem> gp = {
        {"gp_noclip", "Noclip (Invincible)"},
        {"gp_noclip_flash", "Noclip Red Flash on Hit"},
        {"gp_safemode", "Auto Safe Mode", true},
        {"gp_jumphack", "Jump Hack (Infinite Jump)"},
        {"gp_instcomp", "Instant Complete Level"},
        {"gp_nospike", "Ignore Spikes"},
        {"gp_nosolid", "Ignore Solid Blocks"},
        {"gp_nofall", "No Floor / Fall Death"},
        {"gp_antigrav", "Force Inverted Gravity"},
        {"gp_nograv", "Zero Gravity Mode"},
        {"gp_mini", "Force Mini Mode"},
        {"gp_giant", "Force Normal Size"},
        {"gp_dual", "Force Dual Mode"},
        {"gp_single", "Disable Dual Mode"},
        {"gp_autoprac", "Auto Practice on Start"},
        {"gp_pracorb", "All Orbs in Practice"},
        {"gp_fastresp", "Instant Respawn"},
        {"gp_noblink", "No Respawn Blink"},
        {"gp_plat", "Force Platformer Mode"},
        {"gp_classic", "Force Classic Mode"},
        {"gp_freeze", "Freeze Player"},
        {"gp_noinput", "Ignore Player Inputs"},
        {"gp_lowgrav", "Moon Gravity"},
        {"gp_highgrav", "Heavy Gravity"},
        {"gp_nomirror", "Disable Mirror Portals"},
        {"gp_mirror", "Force Mirror Screen"},
        {"gp_pracmus", "Practice Music Sync"},
        {"gp_musspd", "Sync Music to Speed", true},
        {"gp_autoclick", "Auto Clicker (Hold)"},
        {"gp_hitbox_kill", "Stop Noclip at 99%"}
    };
    static const std::vector<OptItem> vis = {
        {"vis_hb", "Show Hitboxes"},
        {"vis_hbtrail", "Show Hitbox Trail"},
        {"vis_hbdeath", "Show Hitboxes on Death"},
        {"vis_hbfill", "Fill Hitbox Interiors"},
        {"vis_hb_player", "Player Hitbox", true},
        {"vis_hb_haz", "Hazard Hitboxes", true},
        {"vis_hb_sol", "Solid Hitboxes", true},
        {"vis_hb_por", "Portal & Orb Hitboxes", true},
        {"vis_notrail", "Hide Icon Trail"},
        {"vis_alwaystrail", "Force Always Trail"},
        {"vis_nowave", "Hide Wave Trail"},
        {"vis_solidwave", "Solid Wave Trail"},
        {"vis_noshake", "Disable Camera Shake"},
        {"vis_nopart", "Disable Particles"},
        {"vis_nopulse", "Disable Orb Pulse"},
        {"vis_noglow", "Disable Object Glow"},
        {"vis_nobg", "Hide Background"},
        {"vis_noground", "Hide Ground"},
        {"vis_nomg", "Hide Middleground"},
        {"vis_hideplayer", "Hide Player Icon"},
        {"vis_hideui", "Hide Progress Bar"},
        {"vis_hidepct", "Hide Percentage Text"},
        {"vis_hideatt", "Hide Attempt Text"},
        {"vis_noflash", "Disable Screen Flash"},
        {"vis_nodeathfx", "No Death Explosion"},
        {"vis_norewind", "No Respawn Effect"},
        {"vis_rainbow", "Rainbow Icon Colors"},
        {"vis_fullbright", "Max Brightness"},
        {"vis_ldm", "Force Low Detail Mode"},
        {"vis_hide_float", "Dim Floating Button"}
    };
    static const std::vector<OptItem> crt = {
        {"crt_copy", "Copy Hack (Any Online Level)"},
        {"crt_verify", "Verify Hack (Upload Unverified)"},
        {"crt_icons", "Unlock All Icons & Colors"},
        {"crt_slider", "Slider Limit Bypass"},
        {"crt_zoom", "Editor Zoom Bypass"},
        {"crt_objlim", "Object Limit Bypass"},
        {"crt_custobj", "Custom Object Bypass"},
        {"crt_freescroll", "Free Editor Scroll"},
        {"crt_nogrid", "Hide Editor Grid"},
        {"crt_notrig", "Hide Trigger Lines"},
        {"crt_nosnap", "Disable Grid Snap"},
        {"crt_smoothtr", "Smooth Playtest Trail"},
        {"crt_songs", "Unlock All Main Songs"},
        {"crt_editany", "Edit Any Online Level"},
        {"crt_viewpass", "Show Level Password"},
        {"crt_layerlock", "Bypass Layer Lock"},
        {"crt_fasttest", "Instant Editor Playtest"},
        {"crt_keeptrail", "Keep Playtest Trail"},
        {"crt_livecol", "Live Color Preview"},
        {"crt_freegroup", "Auto Free Group ID"},
        {"crt_cleanui", "Clean Editor UI"},
        {"crt_shops", "Unlock All Shops"},
        {"crt_vaults", "Unlock All Vaults"},
        {"crt_chests", "Unlock Treasure Room"},
        {"crt_gauntlets", "Unlock All Gauntlets"},
        {"crt_demonfilt", "Unlock Demon Filters"},
        {"crt_nocooldown", "Bypass Comment Cooldown"},
        {"crt_charlim", "Comment Length Bypass"},
        {"crt_nofilter", "Disable Chat Filter"},
        {"crt_safeexit", "Confirm Editor Exit"}
    };
    static const std::vector<OptItem> lbl = {
        {"lbl_wm", "Label: M7 Mod Watermark", true},
        {"lbl_fps", "Label: FPS Counter"},
        {"lbl_cps", "Label: Clicks Counter"},
        {"lbl_acc", "Label: Noclip Accuracy (%)"},
        {"lbl_nd", "Label: Noclip Deaths"},
        {"lbl_att", "Label: Current Attempt"},
        {"lbl_totatt", "Label: Total Attempts"},
        {"lbl_pct", "Label: Exact Progress (%)"},
        {"lbl_time", "Label: Session Time"},
        {"lbl_clock", "Label: Real Clock"},
        {"lbl_spd", "Label: Speedhack"},
        {"lbl_x", "Label: Player X Pos"},
        {"lbl_y", "Label: Player Y Pos"},
        {"lbl_vy", "Label: Player Y Velocity"},
        {"lbl_rot", "Label: Player Rotation"},
        {"lbl_gm", "Label: Current Gamemode"},
        {"lbl_grav", "Label: Gravity State"},
        {"lbl_size", "Label: Player Size"},
        {"lbl_dual", "Label: Dual Status"},
        {"lbl_lvl", "Label: Level Name"},
        {"lbl_id", "Label: Level ID"},
        {"lbl_author", "Label: Level Author"},
        {"lbl_stars", "Label: Level Stars"},
        {"lbl_objs", "Label: Object Count"},
        {"lbl_best", "Label: Level Best (%)"},
        {"lbl_sbest", "Label: Session Best (%)"},
        {"lbl_prac", "Label: Practice/Normal"},
        {"lbl_safe", "Label: Safe Mode Status"},
        {"lbl_cheats", "Label: Active Cheats"},
        {"lbl_ms", "Label: Frame Time (ms)"}
    };
    if (tab == 0) return gp;
    if (tab == 1) return vis;
    if (tab == 2) return crt;
    return lbl;
}
