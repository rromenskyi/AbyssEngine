#ifndef ABYSS_RESOURCEPATHS_H
#define ABYSS_RESOURCEPATHS_H

#define CURSOR_DEFAULT "/data/global/ui/CURSOR/ohand.DC6"

// -- Main Menu
#define TRADEMARK_SCREEN   "/data/global/ui/FrontEnd/trademarkscreenEXP.DC6"
#define GAME_SELECT_SCREEN "/data/global/ui/FrontEnd/gameselectscreenEXP.DC6"
#define D2LOGO_BLACK_LEFT  "/data/global/ui/FrontEnd/D2logoBlackLeft.DC6"
#define D2LOGO_BLACK_RIGHT "/data/global/ui/FrontEnd/D2logoBlackRight.DC6"
#define D2LOGO_FIRE_LEFT   "/data/global/ui/FrontEnd/D2logoFireLeft.DC6"
#define D2LOGO_FIRE_RIGHT  "/data/global/ui/FrontEnd/D2logoFireRight.DC6"

#define WIDE_BUTTON_BLANK   "/data/global/ui/FrontEnd/WideButtonBlank.dc6"
#define MEDIUM_BUTTON_BLANK "/data/global/ui/FrontEnd/MediumButtonBlank.dc6"
#define TALL_BUTTON_BLANK   "/data/global/ui/CharSelect/TallButtonBlank.dc6"
#define SMALL_BUTTON_BLANK  "/data/global/ui/FrontEnd/CancelButtonBlank.dc6"
#define POPUP_OK_CANCEL     "/data/global/ui/FrontEnd/PopUpOkCancel.dc6"
#define TEXTBOX_BLANK       "/data/global/ui/FrontEnd/textbox.dc6"

// -- Character Creation
#define CHARACTER_CREATE_SCREEN "/data/global/ui/FrontEnd/charactercreationscreenEXP.dc6"
#define CHARACTER_CREATE_FIRE   "/data/global/ui/FrontEnd/fire.dc6"
#define CHARACTER_CREATE_HERO   "/data/global/ui/FrontEnd/%s/%s%s.dc6"

// -- Character Selection
#define CHARACTER_SELECT_SCREEN "/data/global/ui/CharSelect/characterselectscreenEXP.dc6"
#define CHARACTER_SELECT_BOX    "/data/global/ui/CharSelect/charselectbox.dc6"

// --- Credits ---

#define RESOURCE_PATH_CREDITS_TEXT = "/data/local/ui/%s/ExpansionCredits.txt"

// --

#define LOADING_SCREEN "/data/global/ui/loading/loadingscreen.DC6"

// -- Levels
#define TILES_PATH          "/data/global/tiles/%s"
#define TABLE_LEVELS        "/data/global/excel/Levels.txt"
#define TABLE_LEVEL_TYPES   "/data/global/excel/LvlTypes.txt"
#define TABLE_LEVEL_WARPS   "/data/global/excel/LvlWarp.txt"
#define TABLE_LEVEL_PRESETS "/data/global/excel/LvlPrest.txt"

// -- Characters
#define CHARACTER_FOLDER_HEROES   "chars"
#define CHARACTER_FOLDER_MONSTERS "monsters"
#define CHARACTER_FOLDER_OBJECTS  "objects"
#define CHARACTER_COF_PATH        "/data/global/%s/%s/cof/%s%s%s.cof"
#define CHARACTER_PART_PATH       "/data/global/%s/%s/%s/%s%s%s%s%s.dcc"
#define TABLE_OBJECTS             "/data/global/excel/Objects.txt"
#define TABLE_AUTO_MAP            "/data/global/excel/AutoMap.txt"
#define TABLE_OBJECT_GROUPS       "/data/global/excel/ObjGroup.txt"
#define TABLE_MISSILES            "/data/global/excel/Missiles.txt"
#define MISSILE_IMAGE_PATH        "/data/global/missiles/%s.dcc"
#define TABLE_MONSTERS            "/data/global/excel/MonStats.txt"
#define TABLE_UNIQUE_MONSTERS     "/data/global/excel/SuperUniques.txt"

// -- Items and heroes
#define ITEM_IMAGE_PATH      "/data/global/items/%s.dc6"
#define TABLE_WEAPONS        "/data/global/excel/weapons.txt"
#define TABLE_ARMOR          "/data/global/excel/armor.txt"
#define TABLE_MISC_ITEMS     "/data/global/excel/misc.txt"
#define TABLE_TREASURE       "/data/global/excel/TreasureClassEx.txt"
#define TABLE_MAGIC_PREFIXES "/data/global/excel/MagicPrefix.txt"
#define TABLE_MAGIC_SUFFIXES "/data/global/excel/MagicSuffix.txt"
#define TABLE_RARE_PREFIXES  "/data/global/excel/RarePrefix.txt"
#define TABLE_RARE_SUFFIXES  "/data/global/excel/RareSuffix.txt"
#define TABLE_ITEM_TYPES     "/data/global/excel/itemtypes.txt"
#define TABLE_TRADERS        "/data/global/excel/npc.txt"
#define TABLE_INVENTORY      "/data/global/excel/inventory.txt"
#define TABLE_SOUNDS         "/data/global/excel/Sounds.txt"
#define SOUND_PATH           "/data/global/sfx/%s"
#define SPEECH_PATH          "/data/local/sfx/%s"
#define TABLE_EXPERIENCE     "/data/global/excel/experience.txt"
#define TABLE_HERO_STATS     "/data/global/excel/charstats.txt"
#define TABLE_SKILLS         "/data/global/excel/Skills.txt"

// -- Texts
#define STRINGS_CLASSIC   "/data/local/lng/eng/string.tbl"
#define STRINGS_EXPANSION "/data/local/lng/eng/expansionstring.tbl"
#define STRINGS_PATCH     "/data/local/lng/eng/patchstring.tbl"

// -- Game Panels
#define PANEL_QUEST_BACK    "/data/global/ui/MENU/questbackground.dc6"
#define PANEL_QUEST_SOCKET  "/data/global/ui/MENU/questsockets.dc6"
#define PANEL_QUEST_TABS    "/data/global/ui/MENU/expquesttabs.dc6"
#define PANEL_QUEST_IMAGE   "/data/global/ui/MENU/a1q%d.dc6"
#define PANEL_CONTROL       "/data/global/ui/PANEL/800ctrlpnl7.dc6"
#define PANEL_GLOBES        "/data/global/ui/PANEL/hlthmana.dc6"
#define PANEL_GLOBE_OVERLAP "/data/global/ui/PANEL/overlap.dc6"
#define PANEL_INVENTORY     "/data/global/ui/PANEL/invchar6.dc6"
#define PANEL_STASH         "/data/global/ui/PANEL/TradeStash.dc6"
#define PANEL_SHOP          "/data/global/ui/PANEL/buysell.dc6"
#define PANEL_SHOP_TABS     "/data/global/ui/PANEL/buyselltabs.dc6"
#define PANEL_BORDER        "/data/global/ui/PANEL/800borderframe.dc6"
#define PANEL_BUTTONS       "/data/global/ui/PANEL/buysellbtn.dc6"
#define PANEL_RUN_BUTTON    "/data/global/ui/PANEL/runbutton.dc6"
#define PANEL_MENU_BUTTON   "/data/global/ui/PANEL/menubutton.dc6"
#define PANEL_MINI          "/data/global/ui/PANEL/minipanel_s.dc6"
#define PANEL_MINI_BUTTONS  "/data/global/ui/PANEL/minipanelbtn.dc6"
#define PANEL_GOLD_BUTTON   "/data/global/ui/PANEL/goldcoinbtn.dc6"
#define AUTO_MAP_IMAGES     "/data/global/ui/AUTOMAP/MaxiMap.dc6"
#define PANEL_WEAPON_TABS   "/data/global/ui/PANEL/invchar6Tab.dc6"
#define PANEL_STAT_POINTS   "/data/global/ui/PANEL/skillpoints.dc6"
#define PANEL_NEW_POINTS    "/data/global/ui/PANEL/level.dc6"
#define PANEL_SKILL_ICONS   "/data/global/ui/SPELLS/Skillicon.dc6"
#define PANEL_CLASS_ICONS   "/data/global/ui/SPELLS/%sSkillicon.dc6"     // With two letters of the class
#define PANEL_SKILL_TREE    "/data/global/ui/SPELLS/skltree_%c_back.dc6" // With a letter of the class

// -- Palettes
#define PALETTE_PATH       "/data/global/Palette/%s/pal.dat"
#define PALETTE_ACT_1      "act1"
#define PALETTE_ACT_2      "act2"
#define PALETTE_ACT_3      "act3"
#define PALETTE_ACT_4      "act4"
#define PALETTE_ACT_5      "act5"
#define PALETTE_END_GAME   "endgame"
#define PALETTE_END_GAME_2 "endgame2"
#define PALETTE_FECHAR     "fechar"
#define PALETTE_LOADING    "loading"
#define PALETTE_MENU_0     "menu0"
#define PALETTE_MENU_1     "menu1"
#define PALETTE_MENU_2     "menu2"
#define PALETTE_MENU_3     "menu3"
#define PALETTE_MENU_4     "menu4"
#define PALETTE_SKY        "sky"
#define PALETTE_STATIC     "static"
#define PALETTE_TRADEMARK  "trademark"
#define PALETTE_UNITS      "units"

// -- Fonts
// From an archive with sharper images, which the user may add to the list in the configuration
#define SHARP_FONT_TITLE  "/data/assets/fonts/ExocetBlizzardMedium.otf"
#define SHARP_FONT_FORMAL "/data/assets/fonts/Formal436BT.ttf"
#define SHARP_CURSOR      "/data/assets/textures/cursor/hand.png"

#define FONTS_FONT6          "/data/local/FONT/%s/font6"
#define FONTS_FONT8          "/data/local/FONT/%s/font8"
#define FONTS_FONT16         "/data/local/FONT/%s/font16"
#define FONTS_FONT24         "/data/local/FONT/%s/font24"
#define FONTS_FONT30         "/data/local/FONT/%s/font30"
#define FONTS_FONT42         "/data/local/FONT/%s/font42"
#define FONTS_FONTFORMAL10   "/data/local/FONT/%s/fontformal10"
#define FONTS_FONTFORMAL11   "/data/local/FONT/%s/fontformal11"
#define FONTS_FONTFORMAL12   "/data/local/FONT/%s/fontformal12"
#define FONTS_FONTEXOCET8    "/data/local/FONT/%s/fontexocet8"
#define FONTS_FONTEXOCET10   "/data/local/FONT/%s/fontexocet10"
#define FONTS_FONTSUCKER     "/data/local/FONT/%s/ReallyTheLastSucker"
#define FONTS_FONTREDICULOUS "/data/local/FONT/%s/fontridiculous"

// -- Music
#define MUSIC_TITLE                     "/data/global/music/introedit.wav"
#define MUSIC_OPTIONS                   "/data/global/music/Common/options.wav"
#define MUSIC_ACT1_ANDARIELACTION       "/data/global/music/Act1/andarielaction.wav"
#define MUSIC_ACT1_BLOODRAVENRESOLUTION "/data/global/music/Act1/bloodravenresolution.wav"
#define MUSIC_ACT1_CAVES                "/data/global/music/Act1/caves.wav"
#define MUSIC_ACT1_CRYPT                "/data/global/music/Act1/crypt.wav"
#define MUSIC_ACT1_DENOFEVILACTION      "/data/global/music/Act1/denofevilaction.wav"
#define MUSIC_ACT1_MONASTERY            "/data/global/music/Act1/monastery.wav"
#define MUSIC_ACT1_TOWN1                "/data/global/music/Act1/town1.wav"
#define MUSIC_ACT1_TRISTRAM             "/data/global/music/Act1/tristram.wav"
#define MUSIC_ACT1_WILD                 "/data/global/music/Act1/wild.wav"
#define MUSIC_ACT2_DESERT               "/data/global/music/Act2/desert.wav"
#define MUSIC_ACT2_HAREM                "/data/global/music/Act2/harem.wav"
#define MUSIC_ACT2_HORADRICACTION       "/data/global/music/Act2/horadricaction.wav"
#define MUSIC_ACT2_LAIR                 "/data/global/music/Act2/lair.wav"
#define MUSIC_ACT2_RADAMENTRESOLUTION   "/data/global/music/Act2/radamentresolution.wav"
#define MUSIC_ACT2_SANCTUARY            "/data/global/music/Act2/sanctuary.wav"
#define MUSIC_ACT2_SEWER                "/data/global/music/Act2/sewer.wav"
#define MUSIC_ACT2_TAINTEDSUNACTION     "/data/global/music/Act2/taintedsunaction.wav"
#define MUSIC_ACT2_TOMBS                "/data/global/music/Act2/tombs.wav"
#define MUSIC_ACT2_TOWN2                "/data/global/music/Act2/town2.wav"
#define MUSIC_ACT2_VALLEY               "/data/global/music/Act2/valley.wav"
#define MUSIC_ACT3_JUNGLE               "/data/global/music/Act3/jungle.wav"
#define MUSIC_ACT3_KURAST               "/data/global/music/Act3/kurast.wav"
#define MUSIC_ACT3_KURASTSEWER          "/data/global/music/Act3/kurastsewer.wav"
#define MUSIC_ACT3_MEFDEATHACTION       "/data/global/music/Act3/mefdeathaction.wav"
#define MUSIC_ACT3_ORBACTION            "/data/global/music/Act3/orbaction.wav"
#define MUSIC_ACT3_SPIDER               "/data/global/music/Act3/spider.wav"
#define MUSIC_ACT3_TOWN3                "/data/global/music/Act3/town3.wav"
#define MUSIC_ACT4_DIABLO               "/data/global/music/Act4/diablo.wav"
#define MUSIC_ACT4_DIABLOACTION         "/data/global/music/Act4/diabloaction.wav"
#define MUSIC_ACT4_FORGEACTION          "/data/global/music/Act4/forgeaction.wav"
#define MUSIC_ACT4_IZUALACTION          "/data/global/music/Act4/izualaction.wav"
#define MUSIC_ACT4_MESA                 "/data/global/music/Act4/mesa.wav"
#define MUSIC_ACT4_TOWN4                "/data/global/music/Act4/town4.wav"
#define MUSIC_ACT5_BAAL                 "/data/global/music/Act5/baal.wav"
#define MUSIC_ACT5_SIEGE                "/data/global/music/Act5/siege.wav"
#define MUSIC_ACT5_SHENK                "/data/global/music/Act5/shenkmusic.wav"
#define MUSIC_ACT5_XTOWN                "/data/global/music/Act5/xtown.wav"
#define MUSIC_ACT5_XTEMPLE              "/data/global/music/Act5/xtemple.wav"
#define MUSIC_ACT5_ICECAVES             "/data/global/music/Act5/icecaves.wav"
#define MUSIC_ACT5_NIHLATHAK            "/data/global/music/Act5/nihlathakmusic.wav"

// -- Videos
#define VIDEO_BLIZZARD_STARTUP_1 "/data/local/video/New_Bliz640x480.bik"
#define VIDEO_BLIZZARD_STARTUP_2 "/data/local/video/BlizNorth640x480.bik"
#endif // ABYSS_RESOURCEPATHS_H
