/***************************************************************************
*                           STAR WARS REALITY 1.0                          *
*--------------------------------------------------------------------------*
* Star Wars Reality Code Additions and changes from the Smaug Code         *
* copyright (c) 1997 by Sean Cooper                                        *
* -------------------------------------------------------------------------*
* Starwars and Starwars Names copyright(c) Lucas Film Ltd.                 *
*--------------------------------------------------------------------------*
* SMAUG 1.0 (C) 1994, 1995, 1996 by Derek Snider                           *
* SMAUG code team: Thoric, Altrag, Blodkai, Narn, Haus,                    *
* Scryn, Rennard, Swordbearer, Gorog, Grishnakh and Tricops                *
* ------------------------------------------------------------------------ *
* Merc 2.1 Diku Mud improvments copyright (C) 1992, 1993 by Michael        *
* Chastain, Michael Quan, and Mitchell Tse.                                *
* Original Diku Mud copyright (C) 1990, 1991 by Sebastian Hammer,          *
* Michael Seifert, Hans Henrik St{rfeldt, Tom Madsen, and Katja Nyboe.     *
* ------------------------------------------------------------------------ *
*		       Online Building and Editing Module		   *
****************************************************************************/

#include <sys/types.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstdint>
#include <filesystem>
#include <unordered_map>
#include "mud.h"


extern int	top_affect;
extern int	top_reset;
extern int	top_ed;
extern bool	fBootDb;
#define BIT_NOTFOUND ((size_t)-1)

static uint64_t s_editor_seq = 0;
static std::unordered_map<const EDITOR_DATA *, uint64_t> s_editor_ids;

static uint64_t get_editor_id( const EDITOR_DATA *edit )
{
    if ( !edit )
        return 0;
    auto it = s_editor_ids.find( edit );
    return ( it != s_editor_ids.end() ) ? it->second : 0;
}

extern bool olc_set_dirty(CHAR_DATA *ch);
extern void fwrite_bitset_noCR(FILE *fp, const char *name, const FLAG_SET &bv);

/* planet constants for vip and wanted flags */

const flag_name  planet_flags [] =
{
    { PLANET_CORUSCANT, 		 "coruscant" },
    { PLANET_KASHYYYK          	, "kashyyyk"},
    { PLANET_RYLOTH            	, "ryloth"},
    { PLANET_RODIA             	, "rodia"},
    { PLANET_NAL_HUTTA            , "nal hutta"},
    { PLANET_MON_CALAMARI       	, "mon calamari"},
    { PLANET_HONOGHR              , "honoghr" },
    { PLANET_GAMORR               , "gamorr"},
    { PLANET_TATOOINE             , "tatooine"},
    { PLANET_ADARI            	, "adari"},
    { PLANET_BYSS		            , "byss"},
    { PLANET_ENDOR		        , "endor"},
    { PLANET_ROCHE		        , "roche"},
    { PLANET_AF_EL		        , "af'el"},
    { PLANET_TRANDOSH		        , "trandosh"},
    { PLANET_CHAD		            , "chad"},
    { PLANET_CORELLIA		        , "corellia"},
    { PLANET_HOTH		            , "hoth"},
    { PLANET_ASTEROID		        , "asteroid"},
    { PLANET_BESPIN   		    , "bespin"},
    { PLANET_KUAT     		    , "kuat"},
    { PLANET_SOCORRO 		        , "socorro"},
    { PLANET_CORULAG 		        , "corulag"},
    { PLANET_HAPES   		        , "hapes"},
    { PLANET_WROONA  		        , "wroona"},
    { PLANET_DATHOMIR  		    , "dathomir"},
    { PLANET_SULLUST		        , "sullust"},
    { PLANET_FALLEEN		        , "falleen"},
    { PLANET_ETTI		            , "etti"},
    { PLANET_MAX                  , "planet_max"},

    { (size_t)-1, nullptr } // terminator	
};

const flag_name  spice_table [] =
{
    { SPICE_GLITTERSTIM, "glitterstim" },
    { SPICE_CARSANUM          	, "corsanum"},
    { SPICE_RYLL            	, "ryll"},
    { SPICE_ANDRIS             	, "andris"},
    { SPICE_LUMNI            , "lumni"},
    { SPICE_LYCIN       	, "lycin"},
	{ SPICE_MAX,				"_spice_max_"},

    { (size_t)-1, nullptr } // terminator	
};

char *  const   crystal_table    [9] =
{
    "non-adegan", "kathracite", "relacite", "danite", "mephite", "ponite", "illum", "corusca", nullptr
};
                	    

const char *  const   ex_flags [] = 
{ 
"isdoor", "closed", "locked", "secret", "swim", "pickproof", "fly", "climb",
"dig", "_r1", "nopassdoor", "hidden", "passage", "portal", "_r2", "_r3",
"can_climb", "can_enter", "can_leave", "auto", "_r4", "searchable", 
"bashed", "bashproof", "nomob", "window", "can_look", "wilderness", nullptr };

const flag_name r_flags[] =
{
    { ROOM_DARK,           "dark" },
    { ROOM_NO_MOB,         "no_mob" },
    { ROOM_INDOORS,        "indoors" },
    { ROOM_CAN_LAND,       "can_land" },
    { ROOM_CAN_FLY,        "can_fly" },
    { ROOM_NO_DRIVING,     "no_driving" },
    { ROOM_NO_MAGIC,       "no_magic" },
    { ROOM_BANK,           "bank" },
    { ROOM_PRIVATE,        "private" },
    { ROOM_SAFE,           "safe" },
    { ROOM_SOLITARY,       "solitary" },
    { ROOM_PET_SHOP,       "pet_shop" },
    { ROOM_ARENA,          "arena" },
    { ROOM_DONATION,       "donation" },
    { ROOM_NODROPALL,      "nodropall" },
    { ROOM_SILENCE,        "silence" },
    { ROOM_LOGSPEECH,      "logspeech" },
    { ROOM_NODROP,         "nodrop" },
    { ROOM_CLANSTOREROOM,  "clanstoreroom" },
    { ROOM_PLR_HOME,       "plr_home" },
    { ROOM_EMPTY_HOME,     "empty_home" },
    { ROOM_TELEPORT,       "teleport" },
    { ROOM_HOTEL,          "hotel" },
    { ROOM_NOFLOOR,        "nofloor" },
    { ROOM_REFINERY,       "refinery" },
    { ROOM_FACTORY,        "factory" },
    { ROOM_RECRUIT,        "recruit" },
    { ROOM_PLR_SHOP,       "plr_shop" },
    { ROOM_SPACECRAFT,     "spacecraft" },
    { ROOM_PROTOTYPE,      "prototype" },
    { ROOM_AUCTION,        "auction" },
	{ ROOM_MAX,				"max"},

    { (size_t)-1, nullptr } // terminator
};

const flag_name aff_flags[] =
{
    { AFF_BLIND,          "blind" },
    { AFF_INVISIBLE,      "invisible" },
    { AFF_DETECT_EVIL,    "detect_evil" },
    { AFF_DETECT_INVIS,   "detect_invis" },
    { AFF_DETECT_MAGIC,   "detect_magic" },
    { AFF_DETECT_HIDDEN,  "detect_hidden" },
    { AFF_WEAKEN,         "weaken" },
    { AFF_SANCTUARY,      "sanctuary" },
    { AFF_FAERIE_FIRE,    "faerie_fire" },
    { AFF_INFRARED,       "infrared" },
    { AFF_CURSE,          "curse" },
    { AFF_ENDURANCE,      "endurance" },
    { AFF_POISON,         "poison" },
    { AFF_PROTECT,        "protect" },
    { AFF_PARALYSIS,      "paralysis" },
    { AFF_SNEAK,          "sneak" },
    { AFF_HIDE,           "hide" },
    { AFF_SLEEP,          "sleep" },
    { AFF_CHARM,          "charm" },
    { AFF_FLYING,         "flying" },
    { AFF_PASS_DOOR,      "pass_door" },
    { AFF_FLOATING,       "floating" },
    { AFF_TRUESIGHT,      "truesight" },
    { AFF_DETECTTRAPS,    "detecttraps" },
    { AFF_SCRYING,        "scrying" },
    { AFF_FIRESHIELD,     "fireshield" },
    { AFF_SHOCKSHIELD,    "shockshield" },
    { AFF_BIND,           "bind" },
    { _AFF_RESERVED_28,   "_reserved_28" },
    { AFF_POSSESS,        "possess" },
    { AFF_BERSERK,        "berserk" },
    { AFF_AQUA_BREATH,    "aqua_breath" },
	{ AFF_MAX,			  "aff_max"},
	{ (size_t)-1, nullptr } // terminator
};

const flag_name  w_flags [] =
{
    { ITEM_TAKE                 , "take"},
    { ITEM_WEAR_FINGER	    	, "finger"},
    { ITEM_WEAR_NECK		    , "neck"},
    { ITEM_WEAR_BODY		    , "body"},
    { ITEM_WEAR_HEAD		    , "head"},
    { ITEM_WEAR_LEGS		    , "legs"},
    { ITEM_WEAR_FEET		    , "feet"},
    { ITEM_WEAR_HANDS		    , "hands"},
    { ITEM_WEAR_ARMS		    , "arms"},
    { ITEM_WEAR_SHIELD	    	, "shield"},
    { ITEM_WEAR_ABOUT		    , "about"},
    { ITEM_WEAR_WAIST		    , "waist"},
    { ITEM_WEAR_WRIST		    , "wrist"},
    { ITEM_WIELD		        , "wield"},
    { ITEM_HOLD		        	, "hold"},
    { ITEM_DUAL_WIELD		    , "_dual_"},
    { ITEM_WEAR_EARS		    , "ears"},
    { ITEM_WEAR_EYES		    , "eyes"},
    { ITEM_MISSILE_WIELD	    , "_missile_"},
    { ITEM_WEAR_FLOATING	    , "floating"},
    { ITEM_WEAR_OVER		    , "over"},
    { ITEM_WEAR_DISGUISE      	, "disguise"},
    { ITEM_WEAR_MAX           	, "maxwear"},
	
    { (size_t)-1, nullptr } // terminator	
};

char *	const	area_flags	[] =
{
"nopkill", "noquest", "changed", "r3", "r4", "r5", "r6", "r7", "r8",
"r9", "r10", "r11", "r12", "r13", "r14", "r15", "r16", "r17",
"r18", "r19","r20","r21","r22","r23","r24",
"r25","r26","r27","r28","r29","r30","r31", nullptr
};

const flag_name o_types[] =
{
    { ITEM_NONE,             "none" },
    { ITEM_LIGHT,            "light" },
    { ITEM_SCROLL,           "scroll" },
    { ITEM_WAND,             "_wand" },
    { ITEM_STAFF,            "staff" },
    { ITEM_WEAPON,           "weapon" },
    { 6,                     "_reserved_6" },
    { 7,                     "_reserved_7" },
    { ITEM_TREASURE,         "treasure" },
    { ITEM_ARMOR,            "armor" },
    { ITEM_POTION,           "potion" },
    { ITEM_ROPE,             "rope" },
    { ITEM_FURNITURE,        "furniture" },
    { ITEM_TRASH,            "trash" },
    { 14,                    "_reserved_14" },
    { ITEM_CONTAINER,        "container" },
    { 16,                    "_reserved_16" },
    { ITEM_DRINK_CON,        "drinkcon" },
    { ITEM_KEY,              "key" },
    { ITEM_FOOD,             "food" },
    { ITEM_MONEY,            "money" },
    { ITEM_PEN,              "pen" },
    { ITEM_BOAT,             "_boat" },
    { ITEM_CORPSE_NPC,       "corpse" },
    { ITEM_CORPSE_PC,        "corpse_pc" },
    { ITEM_FOUNTAIN,         "fountain" },
    { ITEM_PILL,             "pill" },
    { ITEM_BLOOD,            "_blood" },
    { ITEM_BLOODSTAIN,       "_bloodstain" },
    { ITEM_SCRAPS,           "scraps" },
    { 30,                    "_reserved_30" },
    { 31,                    "_reserved_31" },
    { 32,                    "_reserved_32" },
    { 33,                    "_reserved_33" },
    { ITEM_FIRE,             "fire" },
    { ITEM_BOOK,             "book" },
    { ITEM_SWITCH,           "switch" },
    { ITEM_LEVER,            "lever" },
    { ITEM_PULLCHAIN,        "_pullchain" },
    { ITEM_BUTTON,           "button" },
    { 40,                    "_reserved_40" },
    { 41,                    "_reserved_41" },
    { 42,                    "_reserved_42" },
    { 43,                    "_reserved_43" },
    { ITEM_TRAP,             "trap" },
    { ITEM_MAP,              "map" },
    { ITEM_PORTAL,           "_portal" },
    { ITEM_PAPER,            "paper" },
    { ITEM_TINDER,           "_tinder" },
    { ITEM_LOCKPICK,         "lockpick" },
    { 50,                    "_reserved_50" },
    { 51,                    "_reserved_51" },
    { ITEM_OIL,              "_oil" },
    { ITEM_FUEL,             "fuel" },
    { 54,                    "_reserved_54" },
    { 55,                    "_reserved_55" },
    { 56,                    "_reserved_56" },
    { ITEM_AMMO,             "ammo" },
    { 58,                    "_reserved_58" },
    { ITEM_SHOVEL,           "shovel" },
    { ITEM_SALVE,            "salve" },
    { ITEM_RAWSPICE,         "rawspice" },
    { ITEM_LENS,             "lens" },
    { ITEM_CRYSTAL,          "crystal" },
    { ITEM_DURAPLAST,        "duraplast" },
    { ITEM_BATTERY,          "battery" },
    { ITEM_TOOLKIT,          "toolkit" },
    { ITEM_DURASTEEL,        "durasteel" },
    { ITEM_OVEN,             "oven" },
    { ITEM_MIRROR,           "mirror" },
    { ITEM_CIRCUIT,          "circuit" },
    { ITEM_SUPERCONDUCTOR,   "superconductor" },
    { ITEM_COMLINK,          "comlink" },
    { ITEM_MEDPAC,           "medpac" },
    { ITEM_FABRIC,           "fabric" },
    { ITEM_RARE_METAL,       "rare_metal" },
    { ITEM_MAGNET,           "magnet" },
    { ITEM_THREAD,           "thread" },
    { ITEM_SPICE,            "spice" },
    { ITEM_SMUT,             "smut" },
    { ITEM_DEVICE,           "device" },
    { ITEM_SPACECRAFT,       "spacecraft" },
    { ITEM_GRENADE,          "grenade" },
    { ITEM_LANDMINE,         "landmine" },
    { ITEM_GOVERNMENT,       "government" },
    { ITEM_DROID_CORPSE,     "droid_corpse" },
    { ITEM_BOLT,             "bolt" },
    { ITEM_SCOPE,            "scope" },
    { ITEM_FIGHTERCOMP,      "fightercomp" },
    { ITEM_MIDCOMP,          "midcomp" },
    { ITEM_CAPITALCOMP,      "capitalcomp" },
    { ITEM_CHEMICAL,         "chemical" },
    { ITEM_DISGUISE,         "disguise" },
    { ITEM_DIS_FABRIC,       "disguise_fabric" },
    { ITEM_HAIR,             "hair" },
    { ITEM_STUNGRENADE,      "stun_grenade" },
    { ITEM_CARGO,            "cargo" },
    { ITEM_TRACKINGDEVICE,   "_tracking device_" },
    { ITEM_RESOURCE,         "resource" },
    { ITEM_MATERIAL,         "material" },
    { ITEM_COMPOUND,         "compound" },
    { ITEM_SPECIMEN,         "specimen" },
    { ITEM_SALVAGE,          "salvage" },
    { ITEMTYPE_MAX,          "_item max_" },

    { (size_t)-1, nullptr } // terminator	
};

const flag_name a_types[] =
{
    { APPLY_NONE,            "none" },
    { APPLY_STR,             "strength" },
    { APPLY_DEX,             "dexterity" },
    { APPLY_INT,             "intelligence" },
    { APPLY_WIS,             "wisdom" },
    { APPLY_CON,             "constitution" },
    { APPLY_SEX,             "sex" },
    { APPLY_NULL,            "null" },
    { APPLY_LEVEL,           "level" },
    { APPLY_AGE,             "age" },
    { APPLY_HEIGHT,          "height" },
    { APPLY_WEIGHT,          "weight" },
    { APPLY_MANA,            "force" },
    { APPLY_HIT,             "hit" },
    { APPLY_MOVE,            "move" },
    { APPLY_GOLD,            "credits" }, 
    { APPLY_EXP,             "experience" },
    { APPLY_AC,              "armor" },
    { APPLY_HITROLL,         "hitroll" },
    { APPLY_DAMROLL,         "damroll" },
    { APPLY_SAVING_POISON,   "save_poison" },
    { APPLY_SAVING_ROD,      "save_rod" },
    { APPLY_SAVING_PARA,     "save_para" },
    { APPLY_SAVING_BREATH,   "save_breath" },
    { APPLY_SAVING_SPELL,    "save_spell" },
    { APPLY_CHA,             "charisma" },
    { APPLY_AFFECT,          "affected" },
    { APPLY_RESISTANT,       "resistant" },
    { APPLY_IMMUNE,          "immune" },
    { APPLY_SUSCEPTIBLE,     "susceptible" },
    { APPLY_WEAPONSPELL,     "weaponspell" },
    { APPLY_LCK,             "luck" },
    { APPLY_BACKSTAB,        "backstab" },
    { APPLY_PICK,            "pick" },
    { APPLY_TRACK,           "track" },
    { APPLY_STEAL,           "steal" },
    { APPLY_SNEAK,           "sneak" },
    { APPLY_HIDE,            "hide" },
    { _RESERVED_APPLY_38,    "_palm_reserved" },
    { APPLY_DETRAP,          "detrap" },
    { APPLY_DODGE,           "dodge" },
    { APPLY_PEEK,            "peek" },
    { APPLY_SCAN,            "scan" },
    { APPLY_GOUGE,           "gouge" },
    { APPLY_SEARCH,          "search" },
    { APPLY_MOUNT,           "mount" },
    { APPLY_DISARM,          "disarm" },
    { APPLY_KICK,            "kick" },
    { APPLY_PARRY,           "parry" },
    { APPLY_BASH,            "bash" },
    { APPLY_STUN,            "stun" },
    { APPLY_PUNCH,           "punch" },
    { APPLY_CLIMB,           "climb" },
    { APPLY_GRIP,            "grip" },
    { APPLY_SCRIBE,          "scribe" },
    { APPLY_BREW,            "_reserved_brew" },
    { APPLY_WEARSPELL,       "wearspell" },
    { APPLY_REMOVESPELL,     "removespell" },
    { APPLY_EMOTION,         "emotion" },
    { APPLY_MENTALSTATE,     "mentalstate" },
    { APPLY_STRIPSN,         "stripsn" },
    { APPLY_REMOVE,          "remove" },
    { APPLY_DIG,             "dig" },
    { APPLY_FULL,            "full" },
    { APPLY_THIRST,          "thirst" },
    { APPLY_DRUNK,           "drunk" },
    { APPLY_BLOOD,           "blood" },
    { APPLY_SNIPE,           "snipe" },
	{ MAX_APPLY_TYPE, 		 "max_apply_type"},
    { (size_t)-1, nullptr } // terminator	
};


const flag_name act_flags[] =
{
    { ACT_IS_NPC,        "npc" },
    { ACT_SENTINEL,      "sentinel" },
    { ACT_SCAVENGER,     "scavenger" },
    { ACT_AGGRESSIVE,    "aggressive" },
    { ACT_STAY_AREA,     "stay_area" },
    { ACT_WIMPY,         "wimpy" },
    { ACT_PET,           "pet" },
    { ACT_TRAIN,         "train" },
    { ACT_PRACTICE,      "practice" },
    { ACT_IMMORTAL,      "immortal" },
    { ACT_DEADLY,        "deadly" },
    { ACT_POLYSELF,      "polyself" },
    { ACT_META_AGGR,     "meta_aggr" },
    { ACT_GUARDIAN,      "guardian" },
    { ACT_RUNNING,       "running" },
    { ACT_NOWANDER,      "nowander" },
    { ACT_MOUNTABLE,     "mountable" },
    { ACT_MOUNTED,       "mounted" },
    { ACT_SCHOLAR,       "scholar" },
    { ACT_SECRETIVE,     "secretive" },
    { ACT_POLYMORPHED,   "polymorphed" },
    { ACT_MOBINVIS,      "mobinvis" },
    { ACT_NOASSIST,      "noassist" },
    { ACT_NOKILL,        "nokill" },
    { ACT_DROID,         "droid" },
    { ACT_NOCORPSE,      "nocorpse" },
    { ACT_PROTOTYPE,     "prototype" },

    { (size_t)-1, nullptr } // terminator
};

const flag_name pc_flags[] =
{
    { PCFLAG_R0,       "r0" },
    { PCFLAG_R1,       "r1" },
    { PCFLAG_R2,       "deadly" },
    { PCFLAG_UNAUTHED, "unauthed" },
    { PCFLAG_NORECALL, "norecall" },
    { PCFLAG_NOINTRO,  "nointro" },
    { PCFLAG_GAG,      "gag" },
    { PCFLAG_RETIRED,  "retired" },
    { PCFLAG_GUEST,    "guest" },
    { PCFLAG_NOSUMMON, "nosummon" },
    { PCFLAG_PAGERON,  "pageron" },
    { PCFLAG_NOTITLE,  "notitled" },
    { PCFLAG_ROOM,     "room" },
    { PCFLAG_DND,      "dnd" },
	{ PCFLAG_MAX, 	   "_pcflag_max"},

    { (size_t)-1, nullptr } // terminator
};	

const flag_name plr_flags[] =
{
    { PLR_IS_NPC,        "npc" },
    { PLR_BOUGHT_PET,    "bought_pet" },
    { PLR_SHOVEDRAG,     "shovedrag" },
    { PLR_AUTOEXIT,      "autoexit" },
    { PLR_AUTOLOOT,      "autoloot" },
    { PLR_AUTOSAC,       "autosac" },
    { PLR_BLANK,         "blank" },
    { PLR_QUESTOR,       "questor" },
    { PLR_BRIEF,         "brief" },
    { PLR_COMBINE,       "combine" },
    { PLR_PROMPT,        "prompt" },
    { PLR_TELNET_GA,     "telnet_ga" },

    { PLR_HOLYLIGHT,     "holylight" },
    { PLR_WIZINVIS,      "wizinvis" },
    { PLR_ROOMVNUM,      "roomvnum" },

    { PLR_SILENCE,       "silence" },
    { PLR_NO_EMOTE,      "no_emote" },
    { PLR_DONTAUTOFUEL,  "dontautofuel" },
    { PLR_NO_TELL,       "no_tell" },
    { PLR_LOG,           "log" },
    { PLR_DENY,          "deny" },
    { PLR_FREEZE,        "freeze" },
    { PLR_KILLER,        "killer" },
    { PLR_HOME_RESIDENT, "home_resident" },
    { PLR_LITTERBUG,     "litterbug" },
    { PLR_ANSI,          "ansi" },
    { PLR_SOUND,         "sound" },
    { PLR_NICE,          "nice" },
    { PLR_FLEE,          "flee" },
    { PLR_AUTOGOLD,      "autogold" },
    { PLR_AUTOMAP,       "automap" },
    { PLR_AFK,           "afk" },

    { (size_t)-1, nullptr } // terminator
};

char *	const	trap_flags [] =
{
   "room", "obj", "enter", "leave", "open", "close", "get", "put", "pick",
   "unlock", "north", "south", "east", "west", "up", "down", "examine",
   "northeast", "northwest", "southeast", "southwest", "r6", "r7", "r8",
   "r9", "r10", "r11", "r12", "r13", "r14", "r15", nullptr
};

const flag_name wear_locs[] =
{
    { WEAR_LIGHT,          "light" },
    { WEAR_FINGER_L,       "finger1" },
    { WEAR_FINGER_R,       "finger2" },
    { WEAR_NECK_1,         "neck1" },
    { WEAR_NECK_2,         "neck2" },
    { WEAR_BODY,           "body" },
    { WEAR_HEAD,           "head" },
    { WEAR_LEGS,           "legs" },
    { WEAR_FEET,           "feet" },
    { WEAR_HANDS,          "hands" },
    { WEAR_ARMS,           "arms" },
    { WEAR_SHIELD,         "shield" },
    { WEAR_ABOUT,          "about" },
    { WEAR_WAIST,          "waist" },
    { WEAR_WRIST_L,        "wrist1" },
    { WEAR_WRIST_R,        "wrist2" },
    { WEAR_WIELD,          "wield" },
    { WEAR_HOLD,           "hold" },
    { WEAR_DUAL_WIELD,     "dual_wield" },
    { WEAR_EARS,           "ears" },
    { WEAR_EYES,           "eyes" },
    { WEAR_MISSILE_WIELD,  "missile_wield" },
    { WEAR_FLOATING,       "floating" },
    { WEAR_OVER,           "over" },
    { WEAR_RESERVED,       "_reserved_" },
    { WEAR_DISGUISE,       "disguise" },

    { (size_t)-1, nullptr } // terminator
};

const flag_name ris_flags[] =
{
    { RIS_FIRE,        "fire" },
    { RIS_COLD,        "cold" },
    { RIS_ELECTRICITY, "electricity" },
    { RIS_ENERGY,      "energy" },
    { RIS_BLUNT,       "blunt" },
    { RIS_PIERCE,      "pierce" },
    { RIS_SLASH,       "slash" },
    { RIS_ACID,        "acid" },
    { RIS_POISON,      "poison" },
    { RIS_DRAIN,       "drain" },
    { RIS_SLEEP,       "sleep" },
    { RIS_CHARM,       "charm" },
    { RIS_HOLD,        "hold" },
    { RIS_NONMAGIC,    "nonmagic" },
    { RIS_PLUS1,       "plus1" },
    { RIS_PLUS2,       "plus2" },
    { RIS_PLUS3,       "plus3" },
    { RIS_PLUS4,       "plus4" },
    { RIS_PLUS5,       "plus5" },
    { RIS_PLUS6,       "plus6" },
    { RIS_MAGIC,       "magic" },
    { RIS_PARALYSIS,   "paralysis" },
    { RIS_STEAL,       "steal" },

    { (size_t)-1, nullptr } // terminator
};

const flag_name trig_flags[] =
{
    { TRIG_UP,               "up" },
    { TRIG_UNLOCK,           "unlock" },
    { TRIG_LOCK,             "lock" },
    { TRIG_D_NORTH,          "d_north" },
    { TRIG_D_SOUTH,          "d_south" },
    { TRIG_D_EAST,           "d_east" },
    { TRIG_D_WEST,           "d_west" },
    { TRIG_D_UP,             "d_up" },
    { TRIG_D_DOWN,           "d_down" },
    { TRIG_DOOR,             "door" },
    { TRIG_CONTAINER,        "container" },
    { TRIG_OPEN,             "open" },
    { TRIG_CLOSE,            "close" },
    { TRIG_PASSAGE,          "passage" },
    { TRIG_OLOAD,            "oload" },
    { TRIG_MLOAD,            "mload" },
    { TRIG_TELEPORT,         "teleport" },
    { TRIG_TELEPORTALL,      "teleportall" },
    { TRIG_TELEPORTPLUS,     "teleportplus" },
    { TRIG_DEATH,            "death" },
    { TRIG_CAST,             "cast" },
    { TRIG_FAKEBLADE,        "fakeblade" },
    { TRIG_RAND4,            "rand4" },
    { TRIG_RAND6,            "rand6" },
    { TRIG_TRAPDOOR,         "trapdoor" },
    { TRIG_ANOTHEROOM,       "anotherroom" },
    { TRIG_USEDIAL,          "usedial" },
    { TRIG_ABSOLUTEVNUM,     "absolutevnum" },
    { TRIG_SHOWROOMDESC,     "showroomdesc" },
    { TRIG_AUTORETURN,       "autoreturn" },
    { TRIG_TELE_SHOWDESC,    "_tele_showdesc" },
    { TRIG_TELE_TRANSALL,    "_tele_transall" },
    { TRIG_TELE_TRANSALLPLUS,"_tele_transallplus" },

    { (size_t)-1, nullptr }
};

char *	const	part_flags [] =
{
"head", "arms", "legs", "heart", "brains", "guts", "hands", "feet", "fingers",
"ear", "eye", "long_tongue", "eyestalks", "tentacles", "fins", "wings",
"tail", "scales", "claws", "fangs", "horns", "tusks", "tailattack",
"sharpscales", "beak", "haunches", "hooves", "paws", "forelegs", "feathers",
"r1", "r2", nullptr
};

char *	const	attack_flags [] =
{
"r0", "r1", "r2", "r3", "punch", "kick", 
"trip", "r7", "r8", "r9", "backstab", "r11", "r12", "r13", "r14", "r15", "r16", "r17", 
"r18", "r19", "r20", "r21", "r22", "r23", "r24", "r25", "r26", "r27", "r28", "r29",
"r30", "r31", nullptr
};

char *	const	defense_flags [] =
{
"parry", "dodge", "r2", "r3", "r4" ,"r5",
"r6", "r7", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15", "r16", "r17", 
"r18", "disarm", "r20", "grip", "r22", "r23", "r24", "r25", "r26", "r27", "r28", "r29",
"r30", "r31", nullptr
};

/*
 * Note: I put them all in one big set of flags since almost all of these
 * can be shared between mobs, objs and rooms for the exception of
 * bribe and hitprcnt, which will probably only be used on mobs.
 * ie: drop -- for an object, it would be triggered when that object is
 * dropped; -- for a room, it would be triggered when anything is dropped
 *          -- for a mob, it would be triggered when anything is dropped
 *
 * Something to consider: some of these triggers can be grouped together,
 * and differentiated by different arguments... for example:
 *  hour and time, rand and randiw, speech and speechiw
 * 
 */
char *	const	mprog_flags [] =
{
"act", "speech", "rand", "fight", "death", "hitprcnt", "entry", "greet",
"allgreet", "give", "bribe", "hour", "time", "wear", "remove", "sac",
"look", "exa", "zap", "get", "drop", "damage", "repair", "_randiw",
"_speechiw", "pull", "push", "sleep", "rest", "leave", "script", "use", nullptr
};


char *flag_string( int bitvector, const char * const flagarray[] )
{
    static char buf[MAX_STRING_LENGTH];
    uint32_t uvec = static_cast<uint32_t>(bitvector);
    int x;

    buf[0] = '\0';
    if ( !flagarray )
      return buf;

    for ( x = 0; x < 32 && flagarray[x] != nullptr; x++ )
      if ( IS_SET( uvec, 1U << x ) && flagarray[x][0] != '\0' )
      {
			STRAPP( buf, "%s", flagarray[x] );
			STRAPP( buf, " " );
      }
    if ( (x=strlen( buf )) > 0 )
      buf[--x] = '\0';
    
    return buf;
}

char *flag_string(const FLAG_SET &bv, const char * const flagarray[], size_t max_flags)
{
    static char buf[MAX_STRING_LENGTH];
    buf[0] = '\0';

    if (!flagarray)
        return buf;

    for (size_t x = 0; x < max_flags && flagarray[x] != nullptr; x++)
    {
        if (bv.test(x))
        {
            if (flagarray[x][0] == '\0')
                continue;

            STRAPP(buf, "%s", flagarray[x]);
            STRAPP(buf, " ");
        }
    }

    size_t len = strlen(buf);
    if (len > 0)
        buf[len - 1] = '\0';

    return buf;
}

std::string bitset_to_string(const FLAG_SET &bv, const flag_name *table,
                             size_t min_bit,
                             size_t max_bit)
{
    std::string result;

    if (!table)
        return result;

    for (size_t i = 0; table[i].name != nullptr; ++i)
    {
        size_t bit = table[i].bit;

        // Range filter
        if (bit < min_bit || bit > max_bit)
            continue;

        if (bv.test(bit))
        {
            if (!result.empty())
                result += " ";
            result += table[i].name;
        }
    }

    return result;
}

bool string_to_bitset(const std::string& str, FLAG_SET &bv, const flag_name *table, bool clear_first)
{
    if (str.empty() || !table)
        return false;

    if (clear_first)
        bv.reset();

    std::istringstream iss(str);
    std::string token;
    bool found_any = false;

    while (iss >> token)
    {
        for (size_t i = 0; table[i].name != nullptr; ++i)
        {
            if (!str_cmp_utf8(token, table[i].name))
            {
                bv.set(table[i].bit);
                found_any = true;
                break;
            }
        }
    }

    return found_any;
}

const char *flag_bit_name(size_t bit, const flag_name *table)
{
    if (!table)
        return nullptr;

    for (size_t i = 0; table[i].name != nullptr; ++i)
    {
        if (table[i].bit == bit)
            return table[i].name;
    }
    return nullptr;
}

size_t get_flag_partial(const std::string&input,
                        const flag_name *table,
                        size_t start = 0,
                        size_t end = (size_t)-1)
{
    if (input.empty())
        return BIT_NOTFOUND;

    // 1. Exact match first
    for (size_t i = 0; table[i].name != nullptr; ++i)
    {
        size_t bit = table[i].bit;

        if (bit < start)
            continue;

        if (end != BIT_NOTFOUND && bit >= end)
            continue;

        if (!str_cmp_utf8(input, table[i].name))
            return bit;
    }

    // 2. Prefix match
    size_t match = BIT_NOTFOUND;

    for (size_t i = 0; table[i].name != nullptr; ++i)
    {
        size_t bit = table[i].bit;

        if (bit < start)
            continue;

        if (end != BIT_NOTFOUND && bit >= end)
            continue;

        if (!strncasecmp(input.c_str(), table[i].name, input.length()))
        {
            match = bit;
        }
    }

    return match;
}

void set_exclusive_flag(FLAG_SET &bv, size_t first, size_t last, size_t new_flag)
{
    if (new_flag < first || new_flag >= last)
    {
        bug("set_exclusive_flag: invalid flag %zu", new_flag);
        return;
    }

    for (size_t bit = first; bit < last; ++bit)
        bv.clear(bit);

    bv.set(new_flag);
}

void set_weapon_flag(FLAG_SET &bv, size_t new_flag)
{
	set_exclusive_flag(bv, WEAPON_FIRST, WEAPON_MAX, new_flag);
}

bool can_rmodify( CHAR_DATA *ch, ROOM_INDEX_DATA *room )
{
	int vnum = room->vnum;
	AREA_DATA *pArea;

	if ( IS_NPC( ch ) )
	  return FALSE;
	if ( get_trust( ch ) >= ch->game->get_sysdata()->level_modify_proto )
	  return TRUE;
	if ( !ch->pcdata || !(pArea=ch->pcdata->area) )
	{
	  send_to_char( "You must have an assigned area to modify this room.\n", ch );
	  return FALSE;
	}
	if ( vnum >= pArea->low_r_vnum
	&&   vnum <= pArea->hi_r_vnum )
	  return TRUE;

	send_to_char( "That room is not in your allocated range.\n", ch );
	return FALSE;
}

bool can_omodify( CHAR_DATA *ch, OBJ_DATA *obj )
{
	int vnum = obj->pIndexData->vnum;
	AREA_DATA *pArea;
	
	if ( IS_NPC( ch ) )
	  return FALSE;
	if ( get_trust( ch ) >= ch->game->get_sysdata()->level_modify_proto )
	  return TRUE;
	if ( !ch->pcdata || !(pArea=ch->pcdata->area) )
	{
	  send_to_char( "You must have an assigned area to modify this object.\n", ch );
	  return FALSE;
	}
	if ( vnum >= pArea->low_o_vnum
	&&   vnum <= pArea->hi_o_vnum )
	  return TRUE;

	send_to_char( "That object is not in your allocated range.\n", ch );
	return FALSE;
}

bool can_oedit( CHAR_DATA *ch, OBJ_INDEX_DATA *obj )
{
	int vnum = obj->vnum;
	AREA_DATA *pArea;

	if ( IS_NPC( ch ) )
	  return FALSE;
	if ( get_trust( ch ) >= LEVEL_GOD )
	  return TRUE;
	if ( !ch->pcdata || !(pArea=ch->pcdata->area) )
	{
	  send_to_char( "You must have an assigned area to modify this object.\n", ch );
	  return FALSE;
	}
	if ( vnum >= pArea->low_o_vnum
	&&   vnum <= pArea->hi_o_vnum )
	  return TRUE;

	send_to_char( "That object is not in your allocated range.\n", ch );
	return FALSE;
}


bool can_mmodify( CHAR_DATA *ch, CHAR_DATA *mob )
{
	int vnum;
	AREA_DATA *pArea;
	
	if ( mob == ch )
	  return TRUE;

	if ( !IS_NPC( mob ) )
	{
	   if ( get_trust( ch ) >= ch->game->get_sysdata()->level_modify_proto && get_trust(ch) >= 
		get_trust( mob ) )
	     return TRUE;
	   else
	     send_to_char( "You can't do that.\n", ch );
	   return FALSE;
	}

	vnum = mob->pIndexData->vnum;

	if ( IS_NPC( ch ) )
	  return FALSE;
	if ( get_trust( ch ) >= ch->game->get_sysdata()->level_modify_proto )
	  return TRUE;
	if ( !ch->pcdata || !(pArea=ch->pcdata->area) )
	{
	  send_to_char( "You must have an assigned area to modify this mobile.\n", ch );
	  return FALSE;
	}
	if ( vnum >= pArea->low_m_vnum
	&&   vnum <= pArea->hi_m_vnum )
	  return TRUE;

	send_to_char( "That mobile is not in your allocated range.\n", ch );
	return FALSE;
}

bool can_medit( CHAR_DATA *ch, MOB_INDEX_DATA *mob )
{
	int vnum = mob->vnum;
	AREA_DATA *pArea;

	if ( IS_NPC( ch ) )
	  return FALSE;
	if ( get_trust( ch ) >= LEVEL_GOD )
	  return TRUE;
	if ( !ch->pcdata || !(pArea=ch->pcdata->area) )
	{
	  send_to_char( "You must have an assigned area to modify this mobile.\n", ch );
	  return FALSE;
	}
	if ( vnum >= pArea->low_m_vnum
	&&   vnum <= pArea->hi_m_vnum )
	  return TRUE;

	send_to_char( "That mobile is not in your allocated range.\n", ch );
	return FALSE;
}

static bool is_reserved_flag_name( const char *name )
{
	if ( !name || name[0] == '\0' )
		return false;
	if ( !str_prefix( "_reserved_", name ) )
		return true;
	if ( !str_cmp( "_palm_reserved", name ) || !str_cmp( "_randiw", name ) || !str_cmp( "_speechiw", name ) )
		return true;
	const char *p = (name[0] == '_') ? name + 1 : name;
	if ( (p[0] == 'r' || p[0] == 'R') && isdigit(static_cast<unsigned char>(p[1])) )
	{
		for ( size_t i = 2; p[i] != '\0'; ++i )
		{
			if ( !isdigit(static_cast<unsigned char>(p[i])) )
				return false;
		}
		return true;
	}
	return false;
}

int get_otype( const std::string& type )
{
	const flag_name* x;
	x = find_flag(o_types, type);
	if (!x || is_reserved_flag_name(x->name))
		return -1;
	return x->bit;
}

int get_aflag( const std::string& flag )
{
	const flag_name* x;
	x = find_flag(aff_flags, flag);
	if (!x || x->bit == _AFF_RESERVED_28 || is_reserved_flag_name(x->name))
		return -1;
	return x->bit;		
}

int get_spice_flag( const std::string& flag )
{
	const flag_name* x;
	x = find_flag(spice_table, flag);
	if (!x)
		return -1;
	return x->bit;		
}
int get_trapflag( const std::string& flag )
{
    int x;

    for ( x = 0; x < 32 && trap_flags[x] != nullptr; x++ )
      if ( !str_cmp( flag, trap_flags[x] ) )
        return x;
    return -1;
}

int get_atype( const std::string& type )
{
	const flag_name* x;
	x = find_flag(a_types, type);
	if (!x || x->bit == APPLY_BREW || x->bit == _RESERVED_APPLY_38 || is_reserved_flag_name(x->name))
		return -1;
	return x->bit;
}

int get_npc_race( const std::string& type )
{
	const flag_name* x;
	x = find_flag(npc_race, type);
	if (!x)
		return -1;
	return x->bit;	
}

int get_wearloc( const std::string& type )
{
    const flag_name *wear = find_flag( wear_locs, type );
    if ( !wear || !is_valid_wear_location( wear->bit ) )
        return WEAR_NONE;
    return wear->bit;
}

int get_exflag( const std::string& flag )
{
    int x;
    
    for ( x = 0; x <= MAX_EXFLAG && ex_flags[x] != nullptr; x++ )
      if ( !is_reserved_flag_name( ex_flags[x] ) && !str_cmp( flag, ex_flags[x] ) )
        return x;
    return -1;
}

size_t get_rflag( const std::string& flag )
{
	const flag_name* x;
	x = find_flag(r_flags, flag);
	if (!x)
		return BIT_NOTFOUND;
	return x->bit;			
}

int get_mpflag( const std::string& flag )
{
    int x;
    
    for ( x = 0; x < 32 && mprog_flags[x] != nullptr; x++ )
      if ( !is_reserved_flag_name( mprog_flags[x] ) && !str_cmp( flag, mprog_flags[x] ) )
        return x;
    return -1;
}


int get_oflag( const std::string& flag )
{
	return get_flag_partial(flag, obj_flag_table, ITEM_FIRST, ITEM_MAX);
}

size_t get_flag(const std::string& flag, const flag_name *table)
{
    if (flag.empty())
        return (size_t)-1;

    for (size_t i = 0; table[i].name != nullptr; ++i)
    {
        if (!str_cmp_utf8(flag, table[i].name))
            return table[i].bit;
    }

    return (size_t)-1;
}

size_t get_objflag( const std::string& flag )
{
	return get_flag(flag, obj_flag_table);
}

int get_areaflag( const std::string& flag )
{
    int x;

    for ( x = 0; x < 32 && area_flags[x] != nullptr; x++ )
      if ( !str_cmp( flag, area_flags[x] ) )
        return x;
    return -1;
}

int get_wflag( const std::string& flag )
{
	const flag_name* x;
	x = find_flag(w_flags, flag);
	if (!x)
		return -1;
	return x->bit;
}

int get_actflag( const std::string& flag )
{
	size_t ret;
	ret = get_flag_partial(flag,act_flags);
	if (ret == BIT_NOTFOUND)
	  	return -1;
	else
		return ret;
}

int get_vip_flag(const  std::string& flag )
{
	size_t ret;
	ret = get_flag_partial(flag,planet_flags);
	if (ret == BIT_NOTFOUND)
	  	return -1;
	else
		return ret;	
}

int get_wanted_flag(const  std::string& flag )
{
	size_t ret;
	ret = get_flag_partial(flag,planet_flags);
	if (ret == BIT_NOTFOUND)
	  	return -1;
	else
		return ret;	
}

int get_pcflag( const std::string& flag )
{
	const flag_name* x;
	x = find_flag(pc_flags, flag);
	if (!x)
		return -1;
	return x->bit;	
}
int get_plrflag( const std::string& flag )
{
	size_t ret;
	ret = get_flag_partial(flag,plr_flags);
	if (ret == BIT_NOTFOUND)
	  	return -1;
	else
		return ret;
}

int get_risflag( const std::string& flag )
{
	const flag_name* x;
	x = find_flag(ris_flags, flag);
	if (!x)
		return -1;
	return x->bit;		
}

int get_trigflag( const std::string& flag )
{
	const flag_name* x;
	x = find_flag(trig_flags, flag);
	if (!x)
		return -1;
	return x->bit;		
}

int get_partflag( const std::string& flag )
{
    int x;

    for ( x = 0; x < 32 && part_flags[x] != nullptr; x++ )
      if ( !str_cmp( flag, part_flags[x] ) )
        return x;
    return -1;
}

size_t get_attackflag( const std::string& flag )
{
    for ( size_t x = 0; x < 32 && attack_flags[x] != nullptr; ++x )
      if ( !is_reserved_flag_name( attack_flags[x] ) && !str_cmp( flag, attack_flags[x] ) )
        return x;
    return BIT_NOTFOUND;
}

int get_defenseflag( const std::string& flag )
{
    int x;

    for ( x = 0; x < 32 && defense_flags[x] != nullptr; x++ )
      if ( !is_reserved_flag_name( defense_flags[x] ) && !str_cmp( flag, defense_flags[x] ) )
        return x;
    return -1;
}

size_t get_langflag(const std::string& flag)
{
    size_t x;

	x = get_flag_partial(flag, lang_names);
	if ( x == ((size_t)-1))
	    return LANG_UNKNOWN;
	return x;
}

/*
 * Remove carriage returns from a line - Replaced with same function from SWRFUSS - DV 3-13-26
 */
std::string strip_cr( const std::string &str )
{
    std::string result;
    result.reserve( str.size() );

    for ( char c : str )
    {
        if ( c != '\r' )
            result += c;
    }

    return result;
}

void smush_tilde( std::string &str )
{
    if ( str.empty() )
        return;

    char last = str.back();

    for ( char &c : str )
    {
        if ( c == '~' )
            c = '-';
    }

    str.back() = last;
}

char *strip_cr( char *str )
{
    static char newstr[MAX_STRING_LENGTH];

    std::string result = strip_cr( std::string( str ? str : "" ) );

    strncpy( newstr, result.c_str(), MAX_STRING_LENGTH - 1 );
    newstr[MAX_STRING_LENGTH - 1] = '\0';

    return newstr;
}


/*
 * Removes the tildes from a line, except if it's the last character.
 */
void smush_tilde( char *str )
{
    int len;
    char last;
    char *strptr;

    if ( !str )
        return;

    strptr = str;

    len = strlen( str );
    if ( len )
        last = strptr[len - 1];
    else
        last = '\0';

    for ( ; *str != '\0'; str++ )
    {
        if ( *str == '~' )
            *str = '-';
    }

    if ( len )
        strptr[len - 1] = last;
}

void start_editing( CHAR_DATA *ch, char *data )
{
    start_editing( ch, std::string( data ? data : "" ) );
}

void start_editing( CHAR_DATA *ch, const std::string &data )
{
    EDITOR_DATA *edit;
    sh_int lines, size, lpos;
    char c;

    if ( !ch )
        return;

    if ( !ch->desc || ch->desc->closing || ch->desc->write_failed )
    {
        bug( "Fatal: start_editing: no desc" );
        stop_editing( ch );
        ch->last_cmd = NULL;
        return;
    }

    if ( ch->substate == SUB_RESTRICTED )
        bug( "NOT GOOD: start_editing: ch->substate == SUB_RESTRICTED" );

    set_char_color( AT_GREEN, ch );
    send_to_char( "Begin entering your text (/? =help /s =save /c =clear /l =list /f =format)\n", ch );
    send_to_char( "--------------------------------------------------------------------------\n> ", ch );

    if ( !ch->desc || ch->desc->closing || ch->desc->write_failed )
    {
        stop_editing( ch );
        ch->last_cmd = NULL;
        return;
    }

    if ( ch->editor )
    {
        s_editor_ids.erase( ch->editor );
        DISPOSE( ch->editor );
        ch->editor = NULL;
    }

    CREATE( edit, EDITOR_DATA, 1 );
    edit->numlines = 0;
    edit->on_line  = 0;
    edit->size     = 0;

    size = 0;
    lpos = 0;
    lines = 0;

    for ( size_t pos = 0; pos < data.size(); ++pos )
    {
        c = data[pos];
        ++size;

        if ( c == '\r' )
        {
            ;
        }
        else if ( c == '\n' || lpos > MAX_EDITOR_LINE_LEN - 3 )
        {
            if ( lines < MAX_EDITOR_LINES - 1 )
                edit->line[lines][lpos] = '\0';
            lines++;
            lpos = 0;

            if ( lines >= MAX_EDITOR_LINES - 1 )
                break;

            /* If wrapping because of width, keep current char when not newline */
            if ( c != '\n' )
                edit->line[lines][lpos++] = c;
        }
        else
        {
            edit->line[lines][lpos++] = c;
        }

        if ( lines >= MAX_EDITOR_LINES - 1 || size > 4096 )
        {
            if ( lpos > 0 && lines < MAX_EDITOR_LINES - 1 )
            {
                edit->line[lines][lpos] = '\0';
                lines++;
                lpos = 0;
            }
            break;
        }
    }

    if ( (lpos > 0 || lines == 0) && lines < MAX_EDITOR_LINES - 1 )
    {
        edit->line[lines][lpos] = '\0';
        lines++;
    }

    edit->numlines = lines;
    edit->size = size;
    edit->on_line = lines;
    ch->editor = edit;
    s_editor_ids[edit] = ++s_editor_seq;
    ch->desc->connected = CON_EDITING;
}

char *copy_buffer( CHAR_DATA *ch )
{
   std::string buf, tmp;
   sh_int x;

   if ( !ch )
   {
	bug( "copy_buffer: null ch" );
	return STRALLOC( "" );
   } 

   if ( !ch->editor )
   {
	bug( "copy_buffer: null editor" );
	return STRALLOC( "" );
   }

   buf.clear();
   for ( x = 0; x < ch->editor->numlines; x++ )
   {
      tmp = ch->editor->line[x];
      smush_tilde( tmp );
      if ( !tmp.empty() && tmp.back() == '~' )
        tmp.pop_back();
      else
        tmp += "\n";
      buf +=  tmp;
   }
   return STRALLOC( buf );
}

void stop_editing( CHAR_DATA *ch )
{
    if ( !ch )
        return;
    if ( ch->editor )
    {
        s_editor_ids.erase( ch->editor );
        DISPOSE( ch->editor );
        ch->editor = NULL;
    }
    ch->dest_buf  = NULL;
    ch->spare_ptr = NULL;
    ch->substate  = SUB_NONE;
    if ( ch->desc )
    {
        if ( !ch->desc->closing && !ch->desc->write_failed && ch->desc->descriptor >= 0 )
        {
            set_char_color( AT_PLAIN, ch );
            send_to_char( "Done.\n", ch );
        }
        if ( ch->desc->connected == CON_EDITING )
            ch->desc->connected = CON_PLAYING;
    }
}

void invalidate_mprog_editors( MPROG_DATA *mprg )
{
    if ( !mprg )
        return;

    olc_invalidate_target( mprg, "The program you were editing was deleted; editing aborted.\n" );

    for ( CHAR_DATA *ech = first_char; ech; ech = ech->next )
    {
        if ( ech->dest_buf == mprg &&
             ( ech->substate == SUB_MPROG_EDIT ||
               ( ech->substate == SUB_RESTRICTED && ech->desc && ech->desc->connected == CON_EDITING ) ) )
        {
            stop_editing( ech );
            ech->substate = SUB_NONE;
            ech->dest_buf = NULL;
            ech->spare_ptr = NULL;
            ech->last_cmd = NULL;
            if ( ech->desc && ech->desc->connected == CON_EDITING )
                ech->desc->connected = CON_PLAYING;
            if ( ech->desc && !ech->desc->closing && !ech->desc->write_failed && ech->desc->descriptor >= 0 )
                send_to_char( "The program you were editing was deleted; editing aborted.\n", ech );
        }
    }
}

void do_goto( CHAR_DATA *ch, char *argument )
{
    std::string arg;
    ROOM_INDEX_DATA *location;
    CHAR_DATA *fch;
    CHAR_DATA *fch_next;
    ROOM_INDEX_DATA *in_room;
    AREA_DATA *pArea;
    int vnum;

    one_argument( argument, arg );
    if ( arg.empty() )
    {
	send_to_char( "Goto where?\n", ch );
	return;
    }

    if ( ( location = find_location( ch, arg ) ) == NULL )
    {
	vnum = strtoi( arg );
	if ( vnum < 0 || get_room_index( vnum ) )
	{
		send_to_char( "You cannot find that...\n", ch );
		return;
	}
	
	if ( vnum < 1 || IS_NPC(ch) || !ch->pcdata->area )
	{
	  send_to_char( "No such location.\n", ch );
	  return;
	}
	if ( get_trust( ch ) < ch->game->get_sysdata()->level_modify_proto && 
           !( ch->pcdata->bestowments && is_name( "intergoto", ch->pcdata->bestowments) ))
           
	{
	    if ( !ch->pcdata || !(pArea=ch->pcdata->area) )
	    {
		send_to_char( "You must have an assigned area to create rooms.\n", ch );
		return;
	    }
	    if ( vnum < pArea->low_r_vnum
	    ||   vnum > pArea->hi_r_vnum  )
	    {
		send_to_char( "That room is not within your assigned range.\n", ch );
		return;
	    }
	}

	if( !is_valid_vnum( vnum, VCHECK_ROOM ) )
	{
		ch_printf( ch, "Sorry, %d is not a valid vnum!\n", vnum );
		return;
	}	

	location = make_room( ch->game, vnum );
	if ( !location )
	{
	  bug( "Goto: make_room failed" );
	  return;
	}
	location->area = ch->pcdata->area;
	set_char_color( AT_WHITE, ch );
	send_to_char( "Waving your hand, you form order from swirling chaos,\nand step into a new reality...\n", ch );
    }

    if ( room_is_private(ch, location ) )
    {
	if ( get_trust( ch ) < ch->game->get_sysdata()->level_override_private || (ch->top_level == LEVEL_SUPREME ? 0: (location->vnum == IMP_ROOM1?1:(location->vnum == IMP_ROOM2?1:0))))
	{
       send_to_char( "That room is private right now.\n", ch );

	    return;
	}
	else
	    send_to_char( "Overriding private flag!\n", ch );
    }

    if ( get_trust( ch ) < LEVEL_GOD && 
    !( ch->pcdata->bestowments && is_name( "intergoto", ch->pcdata->bestowments) ))
    {
        vnum = strtoi( arg );
    
        if ( !ch->pcdata || !(pArea=ch->pcdata->area) )
        {
  	   send_to_char( "You must have an assigned area to goto.\n", ch );
	   return;
        }
        
        if ( vnum < pArea->low_r_vnum
	||  vnum > pArea->hi_r_vnum )
	{
	    send_to_char( "That room is not within your assigned range.\n", ch );
	    return;
	}
	
	if ( ( ch->in_room->vnum < pArea->low_r_vnum
	||   ch->in_room->vnum > pArea->hi_r_vnum ) && !BV_IS_SET(ch->in_room->room_flags , ROOM_HOTEL) )
	{
	      send_to_char( "Builders can only use goto from a hotel or in their zone.\n", ch );
	      return;
	}
	
    }
    
    in_room = ch->in_room;
    if ( ch->fighting )
	stop_fighting( ch, TRUE );

    if ( !BV_IS_SET(ch->act, PLR_WIZINVIS) )
    {
         if (ch->pcdata && ch->pcdata->bamfout[0] != '\0')
               act( AT_IMMORT, "$T", ch, NULL, ch->pcdata->bamfout ,  TO_ROOM );
          else  
               act( AT_IMMORT, "$n $T", ch, NULL, "leaves in a swirl of the force.",  TO_ROOM );
    }
                                  
                                  
    ch->regoto = ch->in_room->vnum;
    char_from_room( ch );
    if ( ch->mount )
    {
	char_from_room( ch->mount );
	char_to_room( ch->mount, location );
    }
    char_to_room( ch, location );

   if ( !BV_IS_SET(ch->act, PLR_WIZINVIS) )
   {
         if (ch->pcdata && ch->pcdata->bamfin[0] != '\0')
             act( AT_IMMORT, "$T", ch, NULL, ch->pcdata->bamfin ,  TO_ROOM );
         else  
             act( AT_IMMORT, "$n $T", ch, NULL, "enters in a swirl of the Force.",  TO_ROOM );
   }
                               
                               

    char auto_arg[] = "auto";
    do_look( ch, auto_arg );

    if ( ch->in_room == in_room )
      return;
    for ( fch = in_room->first_person; fch; fch = fch_next )
    {
	fch_next = fch->next_in_room;
	if ( fch->master == ch && IS_IMMORTAL(fch) )
	{
	    act( AT_ACTION, "You follow $N.", fch, NULL, ch, TO_CHAR );
	    do_goto( fch, argument );
	}
    }
    return;
}

void do_mset( CHAR_DATA *ch, char *argument )
{
    std::string arg1;
    std::string arg2;
    std::string arg3;
	std::string argstr = argument;
    int  num,size,plus;
    char char1,char2;
    CHAR_DATA *victim;
    int value;
	int i;
    int minattr, maxattr;
    bool lockvictim;
    std::string origarg = argument;

    if ( IS_NPC( ch ) )
    {
	send_to_char( "Mob's can't mset\n", ch );
	return;    
    }

    if ( !ch->desc || ch->desc->closing || ch->desc->write_failed )
    {
	send_to_char( "You have no descriptor\n", ch );
	return;
    }

    switch( ch->substate )
    {
	default:
	  break;
	case SUB_MOB_DESC:
	  if ( !ch->dest_buf )
	  {
		send_to_char( "Fatal error: report to Darrik.\n", ch );
		bug( "do_mset: sub_mob_desc: NULL ch->dest_buf" );
		ch->substate = SUB_NONE;
		return;
	  }
	  victim = (CHAR_DATA *) ch->dest_buf;
	  if ( char_died(victim) )
	  {
		send_to_char( "Your victim died!\n", ch );
		stop_editing( ch );
		return;
	  }
	  STRFREE( victim->description );
	  victim->description = copy_buffer( ch );
	  if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  {
		STRFREE( victim->pIndexData->description );
		victim->pIndexData->description = QUICKLINK( victim->description );
	  }
	  stop_editing( ch );
	  ch->substate = ch->tempnum;
	  return;
    }

    victim = NULL;
    lockvictim = FALSE;
    smash_tilde( argstr );

    if ( ch->substate == SUB_REPEATCMD )
    {
	victim = (CHAR_DATA *)ch->dest_buf;
	if ( !victim || char_died(victim) )
	{
	    send_to_char( "Your victim died!\n", ch );
	    victim = NULL;
	    argstr = "done";
	}
	if ( argstr.empty() || !str_cmp( argstr, " " )
	||   !str_cmp( argstr, "stat" ) )
	{
	    if ( victim )
		do_mstat( ch, victim->name ? victim->name : (char*)"" );
	    else
	        send_to_char( "No victim selected.  Type '?' for help.\n", ch );
	    return;
	}
	if ( !str_cmp( argstr, "done" ) || !str_cmp( argstr, "off" ) )
	{
	    send_to_char( "Mset mode off.\n", ch );
	    ch->substate = SUB_NONE;
	    ch->dest_buf = NULL;
	    if ( ch->pcdata && ch->pcdata->subprompt )
		STRFREE( ch->pcdata->subprompt );
	    return;
	}
    }
    if ( victim )
    {
	lockvictim = TRUE;
	arg1 = (victim->name && victim->name[0] != '\0') ? victim->name : "(unnamed)";
	argstr = one_argument( argstr, arg2 );
	arg3 = argstr;
    }
    else
    {
	lockvictim = FALSE;
	argstr = one_argument( argstr, arg1 );
	argstr = one_argument( argstr, arg2 );
	arg3 = argstr;
    }
/*
    if ( !str_cmp( arg1, "on" ) )
    {
	send_to_char( "Syntax: mset <victim|vnum> on.\n", ch );
	return;
    }
*/
    if ( arg1.empty() || (arg2.empty() && ch->substate != SUB_REPEATCMD)
    ||   !str_cmp( arg1, "?" ) )
    {
	if ( ch->substate == SUB_REPEATCMD )
	{
	    if ( victim )
		send_to_char( "Syntax: <field>  <value>\n",		ch );
	    else
		send_to_char( "Syntax: <victim> <field>  <value>\n",	ch );
	}
	else
	    send_to_char( "Syntax: mset <victim> <field>  <value>\n",	ch );
	send_to_char( "\n",						ch );
	send_to_char( "Field being one of:\n",			ch );
	send_to_char( "  str int wis dex con cha lck frc sex\n",	ch );
	send_to_char( "  credits bank hp force move align race\n",ch );
	send_to_char( "  hitroll damroll armor affected level\n",	ch );
	send_to_char( "  thirst drunk full blood flags\n",		ch );
	send_to_char( "  pos defpos part (see BODYPARTS)\n",		ch );
	send_to_char( "  sav1 sav2 sav3 sav4 sav5 (see SAVINGTHROWS)\n", ch );
	send_to_char( "  resistant immune susceptible (see RIS)\n",	ch );
	send_to_char( "  attack defense numattacks\n",		ch );
	send_to_char( "  speaking speaks (see LANGUAGES)\n",		ch );
	send_to_char( "  name short long description title spec spec2\n", ch );
	send_to_char( "  clan vip wanted commandgroup\n",                  ch );
	send_to_char( "\n",						ch );
	send_to_char( "For editing index/prototype mobiles:\n",	ch );
	send_to_char( "  hitnumdie hitsizedie hitplus (hit points)\n",ch );
	send_to_char( "  damnumdie damsizedie damplus (damage roll)\n",ch );
	send_to_char( "To toggle area flag: aloaded\n",ch);
	return;
    }

    if ( !victim && get_trust( ch ) <= LEVEL_IMMORTAL )
    {
	if ( ( victim = get_char_room( ch, arg1 ) ) == NULL )
	{
	    send_to_char( "They aren't here.\n", ch );
	    return;
	}
    }
    else
    if ( !victim )
    {
	if ( ( victim = get_char_world( ch, arg1 ) ) == NULL )
	{
	    send_to_char( "No one like that in all the realms.\n", ch );
	    return;
	}
    }
    if ( get_trust(ch) < ch->game->get_sysdata()->level_mset_player && (victim != ch) && !IS_NPC( victim ) )
    {
	send_to_char( "You can't do that!\n", ch );
	if ( ch->substate != SUB_RESTRICTED )
	    ch->dest_buf = NULL;
	return;
    }
    if ( get_trust( ch ) < get_trust( victim ) && !IS_NPC( victim ) )
    {
	send_to_char( "You can't do that!\n", ch );
	if ( ch->substate != SUB_RESTRICTED )
	    ch->dest_buf = NULL;
	return;
    }
    if ( lockvictim )
      ch->dest_buf = victim;

    if ( IS_NPC(victim) )
    {
	minattr = 1;
	maxattr = 25;
    }
    else
    {
	minattr = 3;
	maxattr = 25;
    }

/*
    if ( !str_cmp( arg2, "on" ) )
    {
	CHECK_SUBRESTRICTED( ch );
	ch_printf( ch, "Mset mode on. (Editing %s).\n",
		victim->name );
	ch->substate = SUB_REPEATCMD;
	ch->dest_buf = victim;
	if ( ch->pcdata )
	{
	   if ( ch->pcdata->subprompt )
		STRFREE( ch->pcdata->subprompt );
	   if ( IS_NPC(victim) )
		SPRINTF( buf, "<&CMset &W#%d&w> %%i", victim->pIndexData->vnum );
	   else
		SPRINTF( buf, "<&CMset &W%s&w> %%i", victim->name );
	   ch->pcdata->subprompt = STRALLOC( buf );
	}
	return;
    }
 */
 
    value = is_number( arg3 ) ? strtoi( arg3 ) : -1;

    if ( strtoi(arg3) < -1 && value == -1 )
      value = strtoi(arg3);

    if ( !str_cmp( arg2, "str" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < minattr || value > maxattr )
	{
	    ch_printf( ch, "Strength range is %d to %d.\n", minattr, maxattr );
	    return;
	}
	victim->perm_str = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->perm_str = value;
	return;
    }

    if ( !str_cmp( arg2, "int" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < minattr || value > maxattr )
	{
	    ch_printf( ch, "Intelligence range is %d to %d.\n", minattr, maxattr );
	    return;
	}
	victim->perm_int = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->perm_int = value;
	return;
    }

    if ( !str_cmp( arg2, "wis" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < minattr || value > maxattr )
	{
	    ch_printf( ch, "Wisdom range is %d to %d.\n", minattr, maxattr );
	    return;
	}
	victim->perm_wis = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->perm_wis = value;
	return;
    }

    if ( !str_cmp( arg2, "dex" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < minattr || value > maxattr )
	{
	    ch_printf( ch, "Dexterity range is %d to %d.\n", minattr, maxattr );
	    return;
	}
	victim->perm_dex = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->perm_dex = value;
	return;
    }

    if ( !str_cmp( arg2, "con" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < minattr || value > maxattr )
	{
	    ch_printf( ch, "Constitution range is %d to %d.\n", minattr, maxattr );
	    return;
	}
	victim->perm_con = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->perm_con = value;
	return;
    }

    if ( !str_cmp( arg2, "cha" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < minattr || value > maxattr )
	{
	    ch_printf( ch, "Charisma range is %d to %d.\n", minattr, maxattr );
	    return;
	}
	victim->perm_cha = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->perm_cha = value;
	return;
    }

    if ( !str_cmp( arg2, "lck" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < minattr || value > maxattr )
	{
	    ch_printf( ch, "Luck range is %d to %d.\n", minattr, maxattr );
	    return;
	}
	victim->perm_lck = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->perm_lck = value;
	return;
    }
    
    if ( !str_cmp( arg2, "frc" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < 0 || value > 20 )
	{
	    ch_printf( ch, "Frc range is %d to %d.\n", minattr, maxattr );
	    return;
	}
	victim->perm_frc = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->perm_frc = value;
	return;
    }

    if ( !str_cmp( arg2, "sav1" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < -30 || value > 30 )
	{
	    send_to_char( "Saving throw range vs poison is -30 to 30.\n", ch );
	    return;
	}
	victim->saving_poison_death = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->saving_poison_death = value;
	return;
    }

    if ( !str_cmp( arg2, "sav2" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < -30 || value > 30 )
	{
	    send_to_char( "Saving throw range vs wands is -30 to 30.\n", ch );
	    return;
	}
	victim->saving_wand = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->saving_wand = value;
	return;
    }

    if ( !str_cmp( arg2, "sav3" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < -30 || value > 30 )
	{
	    send_to_char( "Saving throw range vs para is -30 to 30.\n", ch );
	    return;
	}
	victim->saving_para_petri = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->saving_para_petri = value;
	return;
    }

    if ( !str_cmp( arg2, "sav4" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < -30 || value > 30 )
	{
	    send_to_char( "Saving throw range vs bad breath is -30 to 30.\n", ch );
	    return;
	}
	victim->saving_breath = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->saving_breath = value;
	return;
    }

    if ( !str_cmp( arg2, "sav5" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < -30 || value > 30 )
	{
	    send_to_char( "Saving throw range vs force powers is -30 to 30.\n", ch );
	    return;
	}
	victim->saving_spell_staff = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->saving_spell_staff = value;
	return;
    }

    if ( !str_cmp( arg2, "sex" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < 0 || value > 2 )
	{
	    send_to_char( "Sex range is 0 to 2.\n", ch );
	    return;
	}
	victim->sex = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->sex = value;
	return;
    }

    if ( !str_cmp( arg2, "race" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	value = get_npc_race( arg3 );
	if ( value < 0 )
	  value = strtoi( arg3 );
	if ( !IS_NPC(victim) && (value < 0 || value >= MAX_RACE) )
	{
	    ch_printf( ch, "Race range is 0 to %d.\n", MAX_RACE-1 );
	    return;
	}
	if ( IS_NPC(victim) && (value < 0 || value >= MAX_NPC_RACE || !flag_bit_name(static_cast<size_t>(value), npc_race)) )
	{
	    send_to_char( "Race range is 0 to 59.\n", ch );
	    return;
	}
	victim->race = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->race = value;
	return;
    }

    if ( !str_cmp( arg2, "armor" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < -300 || value > 300 )
	{
	    send_to_char( "AC range is -300 to 300.\n", ch );
	    return;
	}
	victim->armor = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->ac = value;
	return;
    }

    if ( !str_cmp( arg2, "level" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( !IS_NPC(victim) )
	{
	    send_to_char( "Not on PC's.\n", ch );
	    return;
	}

	if ( value < 0 || value > LEVEL_AVATAR + 5 )
	{
            ch_printf( ch, "Level range is 0 to %d.\n", LEVEL_AVATAR + 5 );
	    return;
	}
	{
	    int ability;
	    for ( ability = 0 ; ability < MAX_ABILITY ; ability++ )
	       victim->skill_level[ability] = value;
	}
	victim->top_level = value;
	victim->armor = (sh_int) ( 100-value*2.5 );
	victim->hitroll = value/5;
	victim->damroll = value/5;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	{
	  victim->pIndexData->level = value;
	  victim->pIndexData->ac = (sh_int ) ( 100-value*2.5 );
	  victim->pIndexData->hitroll = victim->hitroll;
	  victim->pIndexData->damroll = victim->damroll;
	}
    do_mset( ch, (char*)str_printf("%s damnumdie %d",arg1.c_str(), value/10).c_str() );
	do_mset( ch, (char*)str_printf("%s damsizedie %d",arg1.c_str(), 4).c_str() );
	do_mset( ch, (char*)str_printf("%s damplus %d",arg1.c_str(), 2).c_str() );
	do_mset( ch, (char*)str_printf("%s hitnumdie %d",arg1.c_str(), value/5).c_str() );
    do_mset( ch, (char*)str_printf("%s hitsizedie %d",arg1.c_str(), 10).c_str() );
    do_mset( ch, (char*)str_printf("%s hitplus %d",arg1.c_str(), value*10 ).c_str() );
	
	return;
    }

    if ( !str_cmp( arg2, "commandgroup"))
    {
        if (!BV_IS_SET(ch->pcdata->commandgroup,1)) 
          return;
        if ( !can_mmodify( ch, victim ) )
          return;
        if ( IS_NPC(victim) )
        {
            send_to_char( "Not on NPC's.\n", ch );
            return;
        }
        if (value < 0 || value >= MAX_COMMAND_GROUP)
        {
          send_to_char("Command Groups: \n",ch);
          for (i = 0; i <  MAX_COMMAND_GROUP; i++) {
//            SPRINTF(buf,"%d) %s\n",i, get_flag_name(command_groups, i, MAX_COMMAND_GROUP)); 
            send_to_char(str_printf("%d) %s\n",i, get_flag_name(command_groups, i, MAX_COMMAND_GROUP)),ch);
          }
          return;
        }
        BV_TOGGLE_BIT(victim->pcdata->commandgroup,(value));
        send_to_char("Ok.\n",ch);
        return;
    }  
    if ( !str_cmp( arg2, "numattacks" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( !IS_NPC(victim) )
	{
	    send_to_char( "Not on PC's.\n", ch );
	    return;
	}

	if ( value < 0 || value > 20 )
	{
	    send_to_char( "Attacks range is 0 to 20.\n", ch );
	    return;
	}
	victim->numattacks = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->numattacks = value;
	return;
    }

    if ( !str_cmp( arg2, "credits" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	victim->gold = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->gold = value;
	return;
    }

    if ( !str_cmp( arg2, "bank" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if( IS_NPC( victim ) )
	{
	  send_to_char( "Only on PCs\n", ch );
	  return;
	}
	victim->pcdata->bank = value;
	return;
    }

    if ( !str_cmp( arg2, "hitroll" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	victim->hitroll = URANGE(0, value, 85);
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->hitroll = victim->hitroll;
	return;
    }

    if ( !str_cmp( arg2, "damroll" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	victim->damroll = URANGE(0, value, 65);
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->damroll = victim->damroll;
	return;
    }

    if ( !str_cmp( arg2, "hp" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < 1 || value > 32700 )
	{
	    send_to_char( "Hp range is 1 to 32,700 hit points.\n", ch );
	    return;
	}
	victim->max_hit = value;
	return;
    }

    if ( !str_cmp( arg2, "carry_weight" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < 0 || value > 32000 )
	{
	    send_to_char( "Let's be responible, hmm?", ch );
	    return;
	}
	victim->carry_weight = value;
	return;
    }

    if ( !str_cmp( arg2, "nextquest" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < 0 || value > 100 )
	{
	    send_to_char( "Let's be responible, hmm?", ch );
	    victim->nextquest = 0;
	    return;
	}
	victim->nextquest = value;
	return;
    }

    if ( !str_cmp( arg2, "questpoints" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < 0 || value > 2000 )
	{
	    send_to_char( "Let's be responible, hmm?", ch );
	    victim->questpoints = 0;
	    return;
	}
	victim->questpoints = value;
	return;
    }

    if ( !str_cmp( arg2, "force" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < 0 || value > 30000 )
	{
	    send_to_char( "Force range is 0 to 30,000 force points.\n", ch );
	    return;
	}
	victim->max_mana = value;
	return;
    }

    if ( !str_cmp( arg2, "move" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < 0 || value > 30000 )
	{
	    send_to_char( "Move range is 0 to 30,000 move points.\n", ch );
	    return;
	}
	victim->max_move = value;
	return;
    }

    if ( !str_cmp( arg2, "align" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < -1000 || value > 1000 )
	{
	    send_to_char( "Alignment range is -1000 to 1000.\n", ch );
	    return;
	}
	victim->alignment = value;
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->alignment = value;
	return;
    }

    if ( !str_cmp( arg2, "password" ) )
    {
      char *pwdnew;
      char *p;

      if ( get_trust( ch ) < LEVEL_SUB_IMPLEM )
      {
	send_to_char( "You can't do that.\n", ch );
	return;
      }
      if ( IS_NPC( victim ) )
      {
	send_to_char( "Mobs don't have passwords.\n", ch );
	return;
      }

      if ( arg3.length() < 5 )
      {
	send_to_char(
	    "New password must be at least five characters long.\n", ch );
	return;
      }

      /*
       * No tilde allowed because of player file format.
       */
// New SHA256 password hashing - DV 3-12-26
    char pwdhash[65];

	sha256_hash(arg3.c_str(), pwdhash);
	pwdnew = pwdhash;

//      pwdnew = crypt( arg3, ch->name );
      for ( p = pwdnew; *p != '\0'; p++ )
      {
	if ( *p == '~' )
	{
	    send_to_char(
		"New password not acceptable, try again.\n", ch );
	    return;
	}
      }

      STR_DISPOSE( victim->pcdata->pwd );
      victim->pcdata->pwd = str_dup( pwdnew );
      if ( BV_IS_SET(ch->game->get_sysdata()->save_flags, SV_PASSCHG) )
 	save_char_obj( victim );
      send_to_char( "Ok.\n", ch );
      ch_printf( victim, "Your password has been changed by %s.\n", ch->name );
      return;
    }

    if ( !str_cmp( arg2, "quest" ) )
    {
	if ( IS_NPC(victim) )
	{
	    send_to_char( "Not on NPC's.\n", ch );
	    return;
	}

	if ( value < 0 || value > 500 )
	{
	    send_to_char( "The current quest range is 0 to 500.\n", ch );
	    return;
	}

	victim->pcdata->quest_number = value;
	return;
    }

    if ( !str_cmp( arg2, "qpa" ) )
    {
	if ( IS_NPC(victim) )
	{
	    send_to_char( "Not on NPC's.\n", ch );
	    return;
	}

	victim->pcdata->quest_accum = value;
	return;
    }

    if ( !str_cmp( arg2, "qp" ) )
    {
	if ( IS_NPC(victim) )
	{
	    send_to_char( "Not on NPC's.\n", ch );
	    return;
	}

	if ( value < 0 || value > 5000 )
	{
	    send_to_char( "The current quest point range is 0 to 5000.\n", ch );
	    return;
	}

	victim->pcdata->quest_curr = value;
	return;
    }

    if ( !str_cmp( arg2, "mentalstate" ) )
    {
	if ( value < -100 || value > 100 )
	{
	    send_to_char( "Value must be in range -100 to +100.\n", ch );
	    return;
	}
	victim->mental_state = value;
	return;
    }

    if ( !str_cmp( arg2, "emotion" ) )
    {
	if ( value < -100 || value > 100 )
	{
	    send_to_char( "Value must be in range -100 to +100.\n", ch );
	    return;
	}
	victim->emotional_state = value;
	return;
    }

    if ( !str_cmp( arg2, "thirst" ) )
    {
	if ( IS_NPC(victim) )
	{
	    send_to_char( "Not on NPC's.\n", ch );
	    return;
	}

	if ( value < 0 || value > 100 )
	{
	    send_to_char( "Thirst range is 0 to 100.\n", ch );
	    return;
	}

	victim->pcdata->condition[COND_THIRST] = value;
	return;
    }

    if ( !str_cmp( arg2, "drunk" ) )
    {
	if ( IS_NPC(victim) )
	{
	    send_to_char( "Not on NPC's.\n", ch );
	    return;
	}

	if ( value < 0 || value > 100 )
	{
	    send_to_char( "Drunk range is 0 to 100.\n", ch );
	    return;
	}

	victim->pcdata->condition[COND_DRUNK] = value;
	return;
    }

    if ( !str_cmp( arg2, "full" ) )
    {
	if ( IS_NPC(victim) )
	{
	    send_to_char( "Not on NPC's.\n", ch );
	    return;
	}

	if ( value < 0 || value > 100 )
	{
	    send_to_char( "Full range is 0 to 100.\n", ch );
	    return;
	}

	victim->pcdata->condition[COND_FULL] = value;
	return;
    }

    if ( !str_cmp( arg2, "blood" ) )
    {
	if ( IS_NPC(victim) )
	{
	    send_to_char( "Not on NPC's.\n", ch );
	    return;
	}

	if ( value < 0 || value > MAX_LEVEL+10 )
	{
	    ch_printf( ch, "Blood range is 0 to %d.\n", MAX_LEVEL+10 );
	    return;
	}

	victim->pcdata->condition[COND_BLOODTHIRST] = value;
	return;
    }

    if ( !str_cmp( arg2, "name" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( !IS_NPC(victim) && get_trust( ch ) < LEVEL_SUPREME )
	{
	    send_to_char( "Not on PC's.\n", ch );
	    return;
	}

	STRFREE( victim->name );
	victim->name = STRALLOC( arg3 );
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	{
	   STRFREE( victim->pIndexData->player_name );
	   victim->pIndexData->player_name = QUICKLINK( victim->name );
	}
	return;
    }

    if ( !str_cmp( arg2, "minsnoop" ) )
    {
	if ( get_trust( ch ) < LEVEL_SUB_IMPLEM )
	{
	    send_to_char( "You can't do that.\n", ch );
	    return;
	}
	if ( IS_NPC(victim) )
	{
	    send_to_char( "Not on NPC's.\n", ch );
	    return;
	}
	if ( victim->pcdata )
	{
	    victim->pcdata->min_snoop = value;
	    return;
	}
    }

    if ( !str_cmp( arg2, "clan" ) )
    {
	CLAN_DATA *clan;

	if ( get_trust( ch ) < LEVEL_GREATER )
	{
	    send_to_char( "You can't do that.\n", ch );
	    return;
	}
	if ( IS_NPC(victim) )
	{
	    send_to_char( "Not on NPC's.\n", ch );
	    return;
	}

	if( arg3.empty() )
	{
		/*
		* Crash bug fix, oops guess I should have caught this one :)
		* * But it was early in the morning :P --Shaddai/FUSS - DV added 3-13-26
		*/
		if( victim->pcdata->clan == NULL )
		return;
		/*
		* Added a check on immortals so immortals don't take up
		* * any membership space. --Shaddai/FUSS - DV added 3-13-26
		*/
	if( !IS_IMMORTAL( victim ) ) 
		{
		--victim->pcdata->clan->members;
		if( victim->pcdata->clan->members < 0 )
			victim->pcdata->clan->members = 0;
		save_clan( victim->pcdata->clan );
		}
		STRFREE( victim->pcdata->clan_name );
		victim->pcdata->clan_name = STRALLOC( "" );
		victim->pcdata->clan = NULL;
		return;
	}
	clan = get_clan( (arg3) );
	if ( !clan )
	{
	   send_to_char( "No such clan.\n", ch );
	   return;
	}
	if( victim->pcdata->clan != NULL && !IS_IMMORTAL( victim ) ) //--Shaddai/FUSS - DV added 3-13-26
	{
		--victim->pcdata->clan->members;
		if( victim->pcdata->clan->members < 0 )
		victim->pcdata->clan->members = 0;
		save_clan( victim->pcdata->clan );
	}	
	STRFREE( victim->pcdata->clan_name );
	victim->pcdata->clan_name = QUICKLINK( clan->name );
	victim->pcdata->clan = clan;
	if( !IS_IMMORTAL( victim ) ) //--Shaddai/FUSS - DV added 3-13-26
	{
		++victim->pcdata->clan->members;
		save_clan( victim->pcdata->clan );
	}	
	send_to_char( "Done.\nPlease make sure you adjust that clan's members accordingly.\n", ch );
	return;
    }

    
    if ( !str_cmp( arg2, "short" ) )
    {
	STRFREE( victim->short_descr );
	victim->short_descr = STRALLOC( arg3 );
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	{
	   STRFREE( victim->pIndexData->short_descr );
	   victim->pIndexData->short_descr = QUICKLINK( victim->short_descr );
	}
	return;
    }

    if ( !str_cmp( arg2, "long" ) )
    {
	STRFREE( victim->long_descr );
//	SPRINTF( buf, "%s", arg3 );
//	STRAPP( buf, "\n" );
	victim->long_descr = STRALLOC( str_printf("%s\n", arg3.c_str()) );
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	{
	   STRFREE( victim->pIndexData->long_descr );
	   victim->pIndexData->long_descr = QUICKLINK( victim->long_descr );
	}
	return;
    }

    if ( !str_cmp( arg2, "description" ) )
    {
	if ( !arg3.empty() )
	{
	   STRFREE( victim->description );
	   victim->description = STRALLOC( arg3 );
	   if ( IS_NPC( victim ) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	   {
	      STRFREE(victim->pIndexData->description );
	      victim->pIndexData->description = QUICKLINK( victim->description );
	   }
	   return;
	}
	CHECK_SUBRESTRICTED( ch );
	if ( ch->substate == SUB_REPEATCMD )
	  ch->tempnum = SUB_REPEATCMD;
	else
	  ch->tempnum = SUB_NONE;
	ch->substate = SUB_MOB_DESC;
	ch->dest_buf = victim;
	start_editing( ch, victim->description );
	return;
    }

    if ( !str_cmp( arg2, "title" ) )
    {
	if ( IS_NPC(victim) )
	{
	    send_to_char( "Not on NPC's.\n", ch );
	    return;
	}

	set_title( victim, arg3 );
	return;
    }

    if ( !str_cmp( arg2, "spec" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( !IS_NPC(victim) )
	{
	    send_to_char( "Not on PC's.\n", ch );
	    return;
	}

        if ( !str_cmp( arg3, "none" ) )
        {
          victim->spec_fun = NULL;
	  send_to_char( "Special function removed.\n", ch );
	  if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	    victim->pIndexData->spec_fun = victim->spec_fun;
	  return;
        }

	if ( ( victim->spec_fun = spec_lookup( arg3 ) ) == 0 )
	{
	    send_to_char( "No such spec fun.\n", ch );
	    return;
	}
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->spec_fun = victim->spec_fun;
	return;
    }

    if ( !str_cmp( arg2, "spec2" ) )
    {
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( !IS_NPC(victim) )
	{
	    send_to_char( "Not on PC's.\n", ch );
	    return;
	}

        if ( !str_cmp( arg3, "none" ) )
        {
          victim->spec_2 = NULL;
	  send_to_char( "Special function removed.\n", ch );
	  if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	    victim->pIndexData->spec_2 = victim->spec_2;
	  return;
        }

	if ( ( victim->spec_2 = spec_lookup( arg3 ) ) == 0 )
	{
	    send_to_char( "No such spec fun.\n", ch );
	    return;
	}
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->spec_2 = victim->spec_2;
	return;
    }
    if ( !str_cmp( arg2, "whoCloak" ) )
    {
	  if ( IS_NPC(victim) )
     {
	    send_to_char( "Not on NPC's.\n", ch );
	    return;
	  }

     if ( (victim->pcdata) && (victim->pcdata->whoCloak) )
     {
       victim->pcdata->whoCloak = FALSE;
       send_to_char( "This user will no longer be cloaked.\n", ch);
       return;
     }
     if ( (victim->pcdata) && (!(victim->pcdata->whoCloak)) )
     {
       victim->pcdata->whoCloak = TRUE;
       send_to_char( "This user will now be cloaked on the who list!\n", ch);
       return;
     }
     send_to_char( "Error setting whoCloak.", ch);
     return;
   }

   if ( !str_cmp( arg2, "flags" ) )
    {
        bool pcflag;
	if ( !IS_NPC( victim ) && get_trust( ch ) < LEVEL_GREATER )
	{
	    send_to_char( "You can only modify a mobile's flags.\n", ch );
	    return;
	}

	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( argstr.empty() )
	{
	   send_to_char( "Usage: mset <victim> flags <flag> [flag]...\n", ch );
	   send_to_char( "sentinal, scavenger, aggressive, stayarea, wimpy, practice, immortal,\n", ch );
	   send_to_char( "deadly, mountable, guardian, nokill, scholar, noassist, droid, nocorpse,\n", ch );
	   return;
	}
	while ( !argstr.empty() )
	{
        pcflag = FALSE;
	   	argstr = one_argument( argstr, arg3 );
	   	value = IS_NPC( victim) ? get_actflag( arg3 ) : get_plrflag( arg3 );

	   if ( !IS_NPC( victim ) && ( value < 0 ) )
           {
             	pcflag = TRUE;
	    	 	value = get_pcflag( arg3 );
           }
	   if ( value < 0 ||
	        (pcflag ? value >= PCFLAG_MAX
	                : (IS_NPC(victim) ? value >= ACT_MAX : value >= PLR_MAX)) )
	     ch_printf( ch, "Unknown flag: %s\n", arg3.c_str() );
	   else
	   {
	     if ( IS_NPC(victim) && value == ACT_IS_NPC )
	       send_to_char( "If that could be changed, it would cause many problems.\n", ch );
	     else
	     if ( IS_NPC(victim) && value == ACT_POLYMORPHED )
	       send_to_char( "Changing that would be a _bad_ thing.\n", ch);
	     else
	     {
		if ( pcflag )
		  BV_TOGGLE_BIT( victim->pcdata->flags, value );
		else
		{ 
		  BV_TOGGLE_BIT( victim->act, value );
		  /* NPC check added by Gorog */
		  if ( IS_NPC(victim) && (value == ACT_PROTOTYPE) )
		    victim->pIndexData->act = victim->act;
		}
	     }
	   }
	}
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->act = victim->act; 
	return;
    }

    if ( !str_cmp( arg2, "wanted" ) )
    {        
        if ( IS_NPC( victim ) )
        {
            send_to_char( "Wanted flags are for players only.\n", ch );
	    return;
        }
        
	if ( get_trust( ch ) < LEVEL_GREATER )
	{
	    send_to_char( "You are not a high enough level to do that.\n", ch );
	    return;
	}
       
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( argstr.empty() )
	{
	   send_to_char( "Usage: mset <victim> wanted <planet> [planet]...\n", ch );
	   return;
	}
        
        while ( !argstr.empty() )
	{
	   argstr = one_argument( argstr, arg3 );
	   const int flag = get_wanted_flag( arg3 );
	   if ( flag < 0 || flag >= PLANET_MAX )
	     ch_printf( ch, "Unknown flag: %s\n", arg3.c_str() );
	   else
	     BV_TOGGLE_BIT( victim->pcdata->wanted_flags, flag );
        }
        return;
    }

    if ( !str_cmp( arg2, "vip" ) )
    {        
        if ( !IS_NPC( victim ))
        {
            send_to_char( "VIP flags are for mobs only.\n", ch );
	    return;
        }
       
	if ( !can_mmodify( ch, victim ) )
	  return;
	
	if ( argstr.empty() )
	{
	   send_to_char( "Usage: mset <victim> vip <planet> [planet]...\n", ch );
	   return;
	}
        
        while ( !argstr.empty() )
	{
	   argstr = one_argument( argstr, arg3 );
	   const int flag = get_vip_flag( arg3 );
	   if ( flag < 0 || flag >= PLANET_MAX )
	     ch_printf( ch, "Unknown flag: %s\n", arg3.c_str() );
	   else
	     BV_TOGGLE_BIT( victim->vip_flags, flag );
        }
        if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  		victim->pIndexData->vip_flags = victim->vip_flags; 
	return;
    }


    if ( !str_cmp( arg2, "affected" ) )
    {
	if ( !IS_NPC( victim ) && get_trust( ch ) < LEVEL_LESSER )
	{
	    send_to_char( "You can only modify a mobile's flags.\n", ch );
	    return;
	}

	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( argstr.empty() )
	{
	   send_to_char( "Usage: mset <victim> affected <flag> [flag]...\n", ch);
	   return;
	}
	while ( !argstr.empty() )
	{
	   argstr = one_argument( argstr, arg3 );
	   value = get_aflag( arg3 );
	   if ( value < 0 || value >= AFF_MAX )
	     ch_printf( ch, "Unknown flag: %s\n", arg3.c_str() );
	   else
	     BV_TOGGLE_BIT( victim->affected_by, value );
	}
	if ( IS_NPC( victim ) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->affected_by = victim->affected_by; 
	return;
    }

    /*
     * save some more finger-leather for setting RIS stuff
     */
    if ( !str_cmp( arg2, "r" ) )
    {
		if ( !IS_NPC( victim ) && get_trust( ch ) < LEVEL_LESSER )
		{
			send_to_char( "You can only modify a mobile's ris.\n", ch );
			return;
		}
		if ( !can_mmodify( ch, victim ) )
			return;

		do_mset( ch, (char*)str_printf("%s resistant %s",arg1.c_str(), arg3.c_str()).c_str() );
		return;
    }
    if ( !str_cmp( arg2, "i" ) )
    {
		if ( !IS_NPC( victim ) && get_trust( ch ) < LEVEL_LESSER )
		{
			send_to_char( "You can only modify a mobile's ris.\n", ch );
			return;
		}
		if ( !can_mmodify( ch, victim ) )
			return;

		do_mset( ch, (char*)str_printf("%s immune %s",arg1.c_str(), arg3.c_str()).c_str() );
			return;
    }
    if ( !str_cmp( arg2, "s" ) )
    {
		if ( !IS_NPC( victim ) && get_trust( ch ) < LEVEL_LESSER )
		{
			send_to_char( "You can only modify a mobile's ris.\n", ch );
			return;
		}
		if ( !can_mmodify( ch, victim ) )
			return;

		do_mset( ch, (char*)str_printf("%s susceptible %s",arg1.c_str(), arg3.c_str()).c_str() );
			return;
    }
    if ( !str_cmp( arg2, "ri" ) )
    {
	if ( !IS_NPC( victim ) && get_trust( ch ) < LEVEL_LESSER )
	{
	    send_to_char( "You can only modify a mobile's ris.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	    return;

	do_mset( ch, (char*)str_printf("%s resistant %s",arg1.c_str(), arg3.c_str()).c_str() );
	do_mset( ch, (char*)str_printf("%s immune %s",arg1.c_str(), arg3.c_str()).c_str() );
        return;
    }

    if ( !str_cmp( arg2, "rs" ) )
    {
	if ( !IS_NPC( victim ) && get_trust( ch ) < LEVEL_LESSER )
	{
	    send_to_char( "You can only modify a mobile's ris.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	    return;

	do_mset( ch, (char*)str_printf("%s resistant %s",arg1.c_str(), arg3.c_str()).c_str() );
        do_mset( ch, (char*)str_printf("%s susceptible %s",arg1.c_str(), arg3.c_str()).c_str() );
        return;
    }
    if ( !str_cmp( arg2, "is" ) )
    {
	if ( !IS_NPC( victim ) && get_trust( ch ) < LEVEL_LESSER )
	{
	    send_to_char( "You can only modify a mobile's ris.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	    return;

	do_mset( ch, (char*)str_printf("%s immune %s",arg1.c_str(), arg3.c_str()).c_str() );
	do_mset( ch, (char*)str_printf("%s susceptible %s",arg1.c_str(), arg3.c_str()).c_str() );
        return;
    }
    if ( !str_cmp( arg2, "ris" ) )
    {
	if ( !IS_NPC( victim ) && get_trust( ch ) < LEVEL_LESSER )
	{
	    send_to_char( "You can only modify a mobile's ris.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	    return;

	do_mset( ch, (char*)str_printf("%s resistant %s",arg1.c_str(), arg3.c_str()).c_str() );
	do_mset( ch, (char*)str_printf("%s immune %s",arg1.c_str(), arg3.c_str()).c_str() );
	do_mset( ch, (char*)str_printf("%s susceptible %s",arg1.c_str(), arg3.c_str()).c_str() );
        return;
    }

    if ( !str_cmp( arg2, "resistant" ) )
    {
	if ( !IS_NPC( victim ) && get_trust( ch ) < LEVEL_LESSER )
	{
	    send_to_char( "You can only modify a mobile's resistancies.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	    return;
	if ( argstr.empty() )
	{
	   send_to_char( "Usage: mset <victim> resistant <flag> [flag]...\n", ch );
	   return;
	}
	while ( !argstr.empty() )
	{
	   argstr = one_argument( argstr, arg3 );
	   value = get_risflag( arg3 );
	   if ( value < 0 || value >= RIS_MAX )
		ch_printf( ch, "Unknown flag: %s\n", arg3.c_str() );
	   else
		BV_TOGGLE_BIT( victim->resistant, value );
	}
	if ( IS_NPC( victim ) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	   victim->pIndexData->resistant = victim->resistant; 
	return;
    }

    if ( !str_cmp( arg2, "immune" ) )
    {
	if ( !IS_NPC( victim ) && get_trust( ch ) < LEVEL_LESSER )
	{
	    send_to_char( "You can only modify a mobile's immunities.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	    return;
	if ( argstr.empty() )
	{
	    send_to_char( "Usage: mset <victim> immune <flag> [flag]...\n", ch );
	    return;
	}
	while ( !argstr.empty() )
	{
	    argstr = one_argument( argstr, arg3 );
	    value = get_risflag( arg3 );
	    if ( value < 0 || value >= RIS_MAX )
		ch_printf( ch, "Unknown flag: %s\n", arg3.c_str() );
	    else
		BV_TOGGLE_BIT( victim->immune, value );
	}
	if ( IS_NPC( victim ) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	    victim->pIndexData->immune = victim->immune; 
	return;
    }

    if ( !str_cmp( arg2, "susceptible" ) )
    {
	if ( !IS_NPC( victim ) && get_trust( ch ) < LEVEL_LESSER )
	{
	    send_to_char( "You can only modify a mobile's susceptibilities.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	    return;
	if ( argstr.empty() )
	{
	    send_to_char( "Usage: mset <victim> susceptible <flag> [flag]...\n", ch );
	    return;
	}
	while ( !argstr.empty() )
	{
	    argstr = one_argument( argstr, arg3 );
	    value = get_risflag( arg3 );
	    if ( value < 0 || value >= RIS_MAX )
		ch_printf( ch, "Unknown flag: %s\n", arg3.c_str() );
	    else
		BV_TOGGLE_BIT( victim->susceptible, value );
	}
	if ( IS_NPC( victim ) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	    victim->pIndexData->susceptible = victim->susceptible; 
	return;
    }

    if ( !str_cmp( arg2, "part" ) )
    {
	if ( !IS_NPC( victim ) && get_trust( ch ) < LEVEL_LESSER )
	{
	    send_to_char( "You can only modify a mobile's parts.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	    return;
	if ( argstr.empty() )
	{
	    send_to_char( "Usage: mset <victim> part <flag> [flag]...\n", ch );
	    return;
	}
	while ( !argstr.empty() )
	{
	    argstr = one_argument( argstr, arg3 );
	    value = get_partflag( arg3 );
	    if ( value < 0 || value > 31 )
		ch_printf( ch, "Unknown flag: %s\n", arg3.c_str() );
	    else
		TOGGLE_BIT( victim->xflags, 1U << value );
	}
	if ( IS_NPC( victim ) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	    victim->pIndexData->xflags = victim->xflags; 
	return;
    }

    if ( !str_cmp( arg2, "attack" ) )
    {
	if ( !IS_NPC( victim ) )
	{
	    send_to_char( "You can only modify a mobile's attacks.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	    return;
	if ( argstr.empty() )
	{
	    send_to_char( "Usage: mset <victim> attack <flag> [flag]...\n", ch );
	    send_to_char( "punch        kick         trip         backstab\n", ch );
	    return;
	}
	while ( !argstr.empty() )
	{
	    argstr = one_argument( argstr, arg3 );
	    size_t atk_val = get_attackflag( (arg3) );
	    if ( atk_val > 31 )
		ch_printf( ch, "Unknown flag: %s\n", arg3.c_str() );
	    else
		TOGGLE_BIT( victim->attacks, 1U << atk_val );
	}
	if ( IS_NPC( victim ) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	    victim->pIndexData->attacks = victim->attacks; 
	return;
    }

    if ( !str_cmp( arg2, "defense" ) )
    {
	if ( !IS_NPC( victim ) )
	{
	    send_to_char( "You can only modify a mobile's defenses.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	    return;
	if ( argstr.empty() )
	{
	    send_to_char( "Usage: mset <victim> defense <flag> [flag]...\n", ch );
	    send_to_char( "parry        dodge        disarm       grip\n",ch );
	    return;
	}
	while ( !argstr.empty() )
	{
	    argstr = one_argument( argstr, arg3 );
	    value = get_defenseflag( arg3 );
	    if ( value < 0 || value > 31 )
		ch_printf( ch, "Unknown flag: %s\n", arg3.c_str() );
	    else
		TOGGLE_BIT( victim->defenses, 1U << value );
	}
	if ( IS_NPC( victim ) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	    victim->pIndexData->defenses = victim->defenses; 
	return;
    }

    if ( !str_cmp( arg2, "pos" ) )
    {
	if ( !IS_NPC(victim) )
	{
	    send_to_char( "Mobiles only.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	    return;
	if ( value < 0 || value > POS_STANDING )
	{
	    ch_printf( ch, "Position range is 0 to %d.\n", POS_STANDING );
	    return;
	}
	victim->position = value;
	if ( IS_NPC( victim ) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	    victim->pIndexData->position = victim->position; 
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "defpos" ) )
    {
	if ( !IS_NPC(victim) )
	{
	    send_to_char( "Mobiles only.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	    return;
	if ( value < 0 || value > POS_STANDING )
	{
	    ch_printf( ch, "Position range is 0 to %d.\n", POS_STANDING );
	    return;
	}
	victim->defposition = value;
	if ( IS_NPC( victim ) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	    victim->pIndexData->defposition = victim->defposition; 
	send_to_char( "Done.\n", ch );
	return;
    }

    /*
     * save some finger-leather
     */
    if ( !str_cmp( arg2, "hitdie" ) )
    {
	if ( !IS_NPC(victim) )
	{
	    send_to_char( "Mobiles only.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	  return;

        sscanf(arg3.c_str(),"%d %c %d %c %d",&num,&char1,&size,&char2,&plus);
        do_mset( ch, (char*)str_printf("%s hitnumdie %d",arg1.c_str(), num).c_str() );
        do_mset( ch, (char*)str_printf("%s hitsizedie %d",arg1.c_str(), size).c_str() );
        do_mset( ch, (char*)str_printf("%s hitplus %d",arg1.c_str(), plus).c_str() );
        return;
    }
    /*
     * save some more finger-leather
     */
    if ( !str_cmp( arg2, "damdie" ) )
    {
	if ( !IS_NPC(victim) )
	{
	    send_to_char( "Mobiles only.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	  return;

        sscanf(arg3.c_str(),"%d %c %d %c %d",&num,&char1,&size,&char2,&plus);
        do_mset( ch, (char*)str_printf("%s damnumdie %d",arg1.c_str(), num).c_str() );
        do_mset( ch, (char*)str_printf("%s damsizedie %d",arg1.c_str(), size).c_str() );
        do_mset( ch, (char*)str_printf("%s damplus %d",arg1.c_str(), plus).c_str() );
        return;
    }

    if ( !str_cmp( arg2, "hitnumdie" ) )
    {
	if ( !IS_NPC(victim) )
	{
	    send_to_char( "Mobiles only.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < 0 || value > 32767 )
	{
	    send_to_char( "Number of hitpoint dice range is 0 to 30000.\n", ch );
	    return;
	}
	if ( IS_NPC( victim ) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->hitnodice = value;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "hitsizedie" ) )
    {
	if ( !IS_NPC(victim) )
	{
	    send_to_char( "Mobiles only.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < 0 || value > 32767 )
	{
	    send_to_char( "Hitpoint dice size range is 0 to 30000.\n", ch );
	    return;
	}
	if ( IS_NPC( victim ) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->hitsizedice = value;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "hitplus" ) )
    {
	if ( !IS_NPC(victim) )
	{
	    send_to_char( "Mobiles only.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < 0 || value > 32767 )
	{
	    send_to_char( "Hitpoint bonus range is 0 to 30000.\n", ch );
	    return;
	}
	if ( IS_NPC( victim ) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->hitplus = value;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "damnumdie" ) )
    {
	if ( !IS_NPC(victim) )
	{
	    send_to_char( "Mobiles only.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < 0 || value > 100 )
	{
	    send_to_char( "Number of damage dice range is 0 to 100.\n", ch );
	    return;
	}
	if ( IS_NPC( victim ) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->damnodice = value;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "damsizedie" ) )
    {
	if ( !IS_NPC(victim) )
	{
	    send_to_char( "Mobiles only.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	    return;
	if ( value < 0 || value > 100 )
	{
	    send_to_char( "Damage dice size range is 0 to 100.\n", ch );
	    return;
	}
	if ( IS_NPC( victim ) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->damsizedice = value;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "damplus" ) )
    {
	if ( !IS_NPC(victim) )
	{
	    send_to_char( "Mobiles only.\n", ch );
	    return;
	}
	if ( !can_mmodify( ch, victim ) )
	  return;
	if ( value < 0 || value > 1000 )
	{
	    send_to_char( "Damage bonus range is 0 to 1000.\n", ch );
	    return;
	}

	if ( IS_NPC( victim ) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
	  victim->pIndexData->damplus = value;
	send_to_char( "Done.\n", ch );
	return;

    }


    if ( !str_cmp( arg2, "aloaded" ) )
    {
	if ( IS_NPC(victim) )
	{
	    send_to_char( "Player Characters only.\n", ch );
	    return;
	}


	if ( !can_mmodify( ch, victim ) )
	  return;

	if ( !victim->pcdata || !victim->pcdata->area )
	{
	    send_to_char( "They have no assigned area.\n", ch );
	    return;
	}

	if ( !IS_SET(victim->pcdata->area->status, AREA_LOADED ) )
	{
	    SET_BIT( victim->pcdata->area->status, AREA_LOADED );
	    send_to_char( "Your area set to LOADED!\n", victim );
            if ( ch != victim )
	      send_to_char( "Area set to LOADED!\n", ch );
	    return;
	}
	else
	{
	    REMOVE_BIT( victim->pcdata->area->status, AREA_LOADED );
	    send_to_char( "Your area set to NOT-LOADED!\n", victim );
	    if ( ch != victim )
              send_to_char( "Area set to NON-LOADED!\n", ch );
	    return;
	}
    }    
    
    if ( !str_cmp( arg2, "speaks" ) )
    {
    	if ( !can_mmodify( ch, victim ) )
    	    return;
    	if ( argstr.empty() )
    	{
    	    send_to_char( "Usage: mset <victim> speaks <language> [language] ...\n", ch );
    	    return;
    	}
    	while ( !argstr.empty() )
    	{
			argstr = one_argument( argstr, arg3 );
			const size_t lang = get_langflag( arg3 );
			if ( lang == BIT_NOTFOUND || lang >= LANG_MAX )
			{
				ch_printf( ch, "Unknown language: %s\n", arg3.c_str() );
				continue;
			}
			else
				if ( !IS_NPC( victim ) )
				{
					if ( !(VALID_LANG(lang)) )
					{
							ch_printf( ch, "Players may not know %s.\n", arg3.c_str() );
						continue;
					}    		
	    		}
	    	BV_TOGGLE_BIT( victim->speaks, lang );
		}
		if ( !IS_NPC( victim ) )
		{
			BV_REMOVE_BIT( victim->speaks, race_table[victim->race].language );
			if ( !knows_language( victim, victim->speaking, victim ) )
				victim->speaking = race_table[victim->race].language;
		}
		else
			if ( BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
				victim->pIndexData->speaks = victim->speaks;
		send_to_char( "Done.\n", ch );
		return;
    }

    if ( !str_cmp( arg2, "speaking" ) )
    {
		if ( !IS_NPC( victim ) )
		{
			send_to_char( "Players must choose the language they speak themselves.\n", ch );
			return;
		}
		if ( !can_mmodify( ch, victim ) )
			return;
		if ( argstr.empty() )
		{
			send_to_char( "Usage: mset <victim> speaking <language> [language]...\n", ch );
			return;
		}

		argstr = one_argument( argstr, arg3 );
		const size_t lang = get_langflag( arg3 );
		if ( lang == BIT_NOTFOUND || lang >= LANG_MAX )
		{
			ch_printf( ch, "Unknown language: %s\n", arg3.c_str() );
			return;
		}
		else
			victim->speaking = static_cast<int>(lang);

		if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
			victim->pIndexData->speaking = victim->speaking;
		send_to_char( "Done.\n", ch );
		return;
    }

    /*
     * Generate usage message.
     */
    if ( ch->substate == SUB_REPEATCMD )
    {
		void *saved_dest_buf = ch->dest_buf;
		ch->substate = SUB_NONE;
		interpret( ch, origarg );
		if ( char_died( ch ) )
			return;
		if ( ch->substate == SUB_NONE
		&&   ch->editor == nullptr
		&&   get_timerptr( ch, TIMER_DO_FUN ) == nullptr
		&&   ch->dest_buf == saved_dest_buf
		&&   ( !ch->desc || ( ch->desc->connected != CON_EDITING && ch->desc->olc == nullptr ) ) )
		{
			ch->substate = SUB_REPEATCMD;
			ch->last_cmd = do_mset;
		}
    }
    else
    {
	char empty[] = "";
	do_mset( ch, empty );
    }
    return;
}


void do_oset( CHAR_DATA *ch, char *argument )
{
    std::string arg1, arg2, arg3;
	std::string argstr = argument;
    OBJ_DATA *obj, *tmpobj;
    EXTRA_DESCR_DATA *ed;
    bool lockobj;
    std::string origarg = argument;

    int value, tmp;

    if ( IS_NPC( ch ) )
    {
	send_to_char( "Mob's can't oset\n", ch );
	return;    
    }

    if ( !ch->desc || ch->desc->closing || ch->desc->write_failed )
    {
	send_to_char( "You have no descriptor\n", ch );
	return;
    }

    switch( ch->substate )
    {
	default:
	  break;

	case SUB_OBJ_EXTRA:
	  if ( !ch->dest_buf )
	  {
		send_to_char( "Fatal error: report to Thoric.\n", ch );
		bug( "do_oset: sub_obj_extra: NULL ch->dest_buf" );
		ch->substate = SUB_NONE;
		return;
	  }
	  /*
	   * hopefully the object didn't get extracted...
	   * if you're REALLY paranoid, you could always go through
	   * the object and index-object lists, searching through the
	   * extra_descr lists for a matching pointer...
	   */
	  ed  = (EXTRA_DESCR_DATA *) ch->dest_buf;
	  STRFREE( ed->description );
	  ed->description = copy_buffer( ch );
	  tmpobj = (OBJ_DATA * )ch->spare_ptr;
	  stop_editing( ch );
	  ch->dest_buf = tmpobj;
	  ch->substate = ch->tempnum;
	  return;
	
	case SUB_OBJ_LONG:
	  if ( !ch->dest_buf )
	  {
		send_to_char( "Fatal error: report to Thoric.\n", ch );
		bug( "do_oset: sub_obj_long: NULL ch->dest_buf" );
		ch->substate = SUB_NONE;
		return;
	  }
	  obj = (OBJ_DATA *) ch->dest_buf;
	  if ( obj && obj_extracted(obj) )
	  {
		send_to_char( "Your object was extracted!\n", ch );
		stop_editing( ch );
		return;
	  }
	  STRFREE( obj->description );
	  obj->description = copy_buffer( ch );
	  if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	  {
		STRFREE( obj->pIndexData->description );
		obj->pIndexData->description = QUICKLINK( obj->description );
	  }
	  tmpobj = (OBJ_DATA* )ch->spare_ptr;
	  stop_editing( ch );
	  ch->substate = ch->tempnum;
	  ch->dest_buf = tmpobj;
	  return;
    }

    obj = NULL;
    smash_tilde( argstr );

    if ( ch->substate == SUB_REPEATCMD )
    {
	obj = (OBJ_DATA * ) ch->dest_buf;
	if ( obj && obj_extracted(obj) )
	{
	    send_to_char( "Your object was extracted!\n", ch );
	    obj = NULL;
	    argstr = "done";
	}
	if ( argstr.empty() || !str_cmp( argstr, " " )
	||   !str_cmp( argstr, "stat" ) )
	{
	    if ( obj )
		do_ostat( ch, obj->name ? obj->name : (char*)"" );
	    else
	        send_to_char( "No object selected.  Type '?' for help.\n", ch );
	    return;
	}
	if ( !str_cmp( argstr, "done" ) || !str_cmp( argstr, "off" ) )
	{
	    send_to_char( "Oset mode off.\n", ch );
	    ch->substate = SUB_NONE;
	    ch->dest_buf = NULL;
	    if ( ch->pcdata && ch->pcdata->subprompt )
		STRFREE( ch->pcdata->subprompt );
	    return;
	}
    }
    if ( obj )
    {
	lockobj = TRUE;
	arg1 = (obj->name && obj->name[0] != '\0') ? obj->name : "(unnamed)";
	argstr = one_argument( argstr, arg2 );
	arg3 = argstr;
    }
    else
    {
	lockobj = FALSE;
	argstr = one_argument( argstr, arg1 );
	argstr = one_argument( argstr, arg2 );
	arg3 = argstr;
    }

/*
    if ( !str_cmp( arg1, "on" ) )
    {
	send_to_char( "Syntax: oset <object|vnum> on.\n", ch );
	return;
    }
*/

    if ( arg1.empty() || arg2.empty() || !str_cmp( arg1, "?" ) )
    {
	if ( ch->substate == SUB_REPEATCMD )
	{
	    if ( obj )
		send_to_char( "Syntax: <field>  <value>\n",		ch );
	    else
		send_to_char( "Syntax: <object> <field>  <value>\n",	ch );
	}
	else
	    send_to_char( "Syntax: oset <object> <field>  <value>\n",	ch );
	send_to_char( "\n",						ch );
	send_to_char( "Field being one of:\n",			ch );
	send_to_char( "  flags wear level weight cost timer\n",	ch );
	send_to_char( "  name short long desc ed rmed actiondesc\n",	ch );
	send_to_char( "  type value0 value1 value2 value3 value4 value5\n",	ch );
	send_to_char( "  affect rmaffect layers\n",				ch );
	send_to_char( "For weapons:             For armor:\n",	ch );
	send_to_char( "  weapontype condition     ac condition\n",	ch );
	send_to_char( "  numdamdie sizedamdie                  \n",   ch );
	send_to_char( "  charges   maxcharges                  \n",   ch );
	send_to_char( "For potions, pills:\n",		ch );
	send_to_char( "  slevel spell1 spell2 spell3\n",		ch );
	send_to_char( "For devices:\n",			ch );
	send_to_char( "  slevel spell maxcharges charges\n",		ch );
	send_to_char( "For salves:\n",			ch );
	send_to_char( "  slevel spell1 spell2 maxdoses delay (keep low - delay is anoying)\n",		ch );
	send_to_char( "For containers:          For levers and switches:\n", ch );
	send_to_char( "  cflags key capacity      tflags\n",		ch );
	send_to_char( "For rawspice:            For ammo and batteries:\n",		ch );
	send_to_char( "  spicetype  grade         charges (at least 1000 for ammo)\n",		ch );
	send_to_char( "For crystals:\n",		ch );
	send_to_char( "  gemtype\n",		ch );
	return;
    }

    if ( !obj && get_trust(ch) <= LEVEL_IMMORTAL )
    {
	if ( ( obj = get_obj_here( ch, arg1 ) ) == NULL )
	{
	   send_to_char( "You can't find that here.\n", ch );
	   return;
	}
    }
    else
    if ( !obj )
    {
	if ( ( obj = get_obj_world( ch, arg1 ) ) == NULL )
	{
	   send_to_char( "There is nothing like that in all the realms.\n", ch );
	   return;
 	}
    }
    if ( lockobj )
	ch->dest_buf = obj;
    else if ( ch->substate != SUB_RESTRICTED )
        ch->dest_buf = NULL;

    separate_obj( obj );
	
    value = strtoi( arg3 );

/*
    if ( !str_cmp( arg2, "on" ) )
    {
	ch_printf( ch, "Oset mode on. (Editing '%s' vnum %d).\n",
		obj->name, obj->pIndexData->vnum );
	ch->substate = SUB_REPEATCMD;
	ch->dest_buf = obj;
	if ( ch->pcdata )
	{
	   if ( ch->pcdata->subprompt )
		STRFREE( ch->pcdata->subprompt );
	   SPRINTF( buf, "<&COset &W#%d&w> %%i", obj->pIndexData->vnum );
	   ch->pcdata->subprompt = STRALLOC( buf );
	}
	return;
    }
*/

    if ( !str_cmp( arg2, "value0" ) || !str_cmp( arg2, "v0" ) )
    {
	if ( !can_omodify( ch, obj ) )
	  return;
	obj->value[0] = value;
	if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	  obj->pIndexData->value[0] = value;
	return;
    }

    if ( !str_cmp( arg2, "value1" ) || !str_cmp( arg2, "v1" ) )
    {
	if ( !can_omodify( ch, obj ) )
	  return;
	obj->value[1] = value;
	if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	  obj->pIndexData->value[1] = value;
	return;
    }

    if ( !str_cmp( arg2, "value2" ) || !str_cmp( arg2, "v2" ) )
    {
	if ( !can_omodify( ch, obj ) )
	  return;
	obj->value[2] = value;
	if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	{
	  obj->pIndexData->value[2] = value;
	  if ( obj->item_type == ITEM_WEAPON && value != 0 )
	    obj->value[2] = obj->pIndexData->value[1] * obj->pIndexData->value[2];
	}
	return;
    }

    if ( !str_cmp( arg2, "value3" ) || !str_cmp( arg2, "v3" ) )
    {
	if ( !can_omodify( ch, obj ) )
	  return;
	obj->value[3] = value;
	if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	  obj->pIndexData->value[3] = value;
	if ( obj->item_type == ITEM_WEAPON && value >= 0
	&&   static_cast<size_t>(value) + WEAPON_FIRST < WEAPON_MAX )
	{
	  set_weapon_flag( obj->objflags, WEAPON_FIRST + static_cast<size_t>(value) );
	  if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	    set_weapon_flag( obj->pIndexData->objflags, WEAPON_FIRST + static_cast<size_t>(value) );
	}
	return;
    }

    if ( !str_cmp( arg2, "value4" ) || !str_cmp( arg2, "v4" ) )
    {
	if ( !can_omodify( ch, obj ) )
	  return;
	obj->value[4] = value;
	if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	  obj->pIndexData->value[4] = value;
	return;
    }

    if ( !str_cmp( arg2, "value5" ) || !str_cmp( arg2, "v5" ) )
    {
	if ( !can_omodify( ch, obj ) )
	  return;
	obj->value[5] = value;
	if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	  obj->pIndexData->value[5] = value;
	return;
    }

    if ( !str_cmp( arg2, "type" ) )
    {
	if ( !can_omodify( ch, obj ) )
	  return;
	if ( argstr.empty() )
	{
	   send_to_char( "Usage: oset <object> type <type>\n", ch );
	   send_to_char( "Possible Types:\n", ch );
           send_to_char( "None        Light\n", ch );
           send_to_char( "Treasure    Armor      Comlink    Fabric      Grenade\n", ch );
           send_to_char( "Furniture   Trash      Container  Drink_con   Landmine\n", ch );
           send_to_char( "Key         Food       Money      Pen         Fuel\n", ch );
           send_to_char( "Fountain    Pill       Weapon     Medpac\n", ch );
           send_to_char( "Fire        Book       Superconductor         Rare_metal\n", ch );
           send_to_char( "Switch      Lever      Button     Government\n", ch );
           send_to_char( "Trap        Map        Portal     Paper       Magnet\n", ch );
           send_to_char( "Lockpick    Shovel     Thread     Smut        Ammo\n", ch );
           send_to_char( "Rawspice    Lens       Crystal    Duraplast   Battery\n", ch );	   
           send_to_char( "Toolkit     Durasteel  Oven       Mirror      Circuit\n", ch );	   
           send_to_char( "Potion      Salve      Pill       Device      Spacecraft\n", ch );	   
           send_to_char( "Bolt        Chemical\n", ch );	   
           return;
	}
	value = get_otype( argstr );
	if ( value < 1 )
	{
	     ch_printf( ch, "Unknown type: %s\n", arg3.c_str() );
	     return;	
	}
	obj->item_type = (sh_int) value;
	if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	  obj->pIndexData->item_type = obj->item_type; 
	return;	
    }

    if ( !str_cmp( arg2, "flags" ) )
    {
		if ( !can_omodify( ch, obj ) )
		return;
		if ( argstr.empty() )
		{
		send_to_char( "Usage: oset <object> flags <flag> [flag]...\n", ch );
		send_to_char( "glow, dark, magic, bless, antievil, noremove, antisith, antisoldier,\n", ch );
			send_to_char( "donation, covering, hum, invis, nodrop, antigood, antipilot, anticitizen\n", ch );
			send_to_char( "antineutral, inventory, antithief, antijedi, clanobject, antihunter\n", ch );
		send_to_char( "small_size, human_size, large_size, hutt_size, contraband\n", ch );
		return;
		}
		while ( !argstr.empty() )
		{
		argstr = one_argument( argstr, arg3 );
		value = get_oflag( arg3 );
		if ( value < 0 )
			ch_printf( ch, "Unknown flag: %s\n", arg3.c_str() );
		else
		{
			BV_TOGGLE_BIT(obj->objflags, value);
			if ( value == ITEM_PROTOTYPE )
				obj->pIndexData->objflags = obj->objflags;
		}
		}
		if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
		obj->pIndexData->objflags = obj->objflags; 
		return;
	}

		if ( !str_cmp( arg2, "objflags" ) )
		{
			if ( !can_omodify( ch, obj ) )
				return;

			if ( argstr.empty() )
			{
				send_to_char( "Usage: oset <object> objflags <flag(s)>...\n", ch );
				std::string result;

				for (size_t i = 0; obj_flag_table[i].name != nullptr; ++i)
				{
					if (!result.empty())
						result += " ";
					result += obj_flag_table[i].name;
				}
				send_to_char( result + "\n", ch );
				return;
			}			

			while ( !argstr.empty() )
			{
				argstr = one_argument( argstr, arg3 );
				const size_t flag = get_objflag( arg3 );
				if ( flag >= ITEM_MAX )
					ch_printf( ch, "Unknown flag: %s\n", arg3.c_str() );
				else
					BV_TOGGLE_BIT( obj->objflags, flag );
			}
			if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
				obj->pIndexData->objflags = obj->objflags; 
			return;
		}


		if ( !str_cmp( arg2, "trigflags" ) )
		{
			if ( !can_omodify( ch, obj ) )
				return;

			if ( argstr.empty() )
			{
				send_to_char( "Usage: oset <object> trigflags <flag(s)>...\n", ch );
				std::string result;

				for (size_t i = 0; trig_flags[i].name != nullptr; ++i)
				{
					if (!result.empty())
						result += " ";
					result += trig_flags[i].name;
				}
				send_to_char( result + "\n", ch );
				return;
			}			

			while ( !argstr.empty() )
			{
				argstr = one_argument( argstr, arg3 );
				value = get_trigflag( arg3 );
				if ( value >= 0 && value < TRIG_MAX )
					BV_TOGGLE_BIT(obj->trig_flags, value);
				else
					ch_printf( ch, "Unknown flag: %s\n", arg3.c_str() );
			}
			if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
				obj->pIndexData->trig_flags = obj->trig_flags; 
			return;
		}


    if ( !str_cmp( arg2, "wear" ) )
    {
	if ( !can_omodify( ch, obj ) )
	  return;
	if ( argstr.empty() )
	{
	   send_to_char( "Usage: oset <object> wear <flag> [flag]...\n", ch );
           send_to_char( "Possible locations:\n", ch );
           send_to_char( "take   finger   neck    body    head   legs\n", ch );
           send_to_char( "feet   hands    arms    shield  about  waist\n", ch );
           send_to_char( "wrist  wield    hold    ears    eyes   floating\n", ch );
           send_to_char( "over   disguise\n", ch );
	   return;
	}
	while ( !argstr.empty() )
	{
	   argstr = one_argument( argstr, arg3 );
	   value = get_wflag( arg3 );
	   if ( value < 0 || value >= ITEM_WEAR_MAX )
	     ch_printf( ch, "Unknown flag: %s\n", arg3.c_str() );
	   else
	     BV_TOGGLE_BIT( obj->wear_flags, value );
	}

	if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	  obj->pIndexData->wear_flags = obj->wear_flags;
	return;
    }

    if ( !str_cmp( arg2, "level" ) )
    {
	if ( !can_omodify( ch, obj ) )
	  return;
	obj->level = value;
	return;
    }

    if ( !str_cmp( arg2, "weight" ) )
    {
	if ( !can_omodify( ch, obj ) )
	  return;
	obj->weight = value;
	if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	  obj->pIndexData->weight = value;
	return;
    }

    if ( !str_cmp( arg2, "cost" ) )
    {
	if ( !can_omodify( ch, obj ) )
	  return;
	obj->cost = value;
	if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	  obj->pIndexData->cost = value;
	return;
    }

    if ( !str_cmp( arg2, "layers" ) )
    {
	if ( !can_omodify( ch, obj ) )
	  return;
	if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	  obj->pIndexData->layers = value;
	else
	  send_to_char( "Item must have prototype flag to set this value.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "timer" ) )
    {
	if ( !can_omodify( ch, obj ) )
	  return;
	obj->timer = value;
	return;
    }
	
    if ( !str_cmp( arg2, "name" ) )
    {
		if ( !can_omodify( ch, obj ) )
			return;
		if( arg3.empty() )
		{
			send_to_char( "&WYou &RMUST choose a new name\n", ch );
			return;
		}
		STRFREE( obj->name );
		obj->name = STRALLOC( arg3 );
		if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
		{
		STRFREE(obj->pIndexData->name );
		obj->pIndexData->name = QUICKLINK( obj->name );
		}
		return;
    }

    if ( !str_cmp( arg2, "short" ) )
    {
	STRFREE( obj->short_descr );
	obj->short_descr = STRALLOC( arg3 );
	if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	{
	   STRFREE(obj->pIndexData->short_descr );
	   obj->pIndexData->short_descr = QUICKLINK( obj->short_descr );
	}
        else
        /* Feature added by Narn, Apr/96 
	 * If the item is not proto, add the word 'rename' to the keywords
	 * if it is not already there.
	 */
        {
          if ( !obj->name || str_infix( "rename", obj->name ) )
          {
            std::string updated = (obj->name && obj->name[0] != '\0')
                ? str_printf("%s %s", obj->name, "rename")
                : std::string("rename");
            if ( obj->name )
                STRFREE( obj->name );
            obj->name = STRALLOC( updated );
          }
        }
	return;
    }

    if ( !str_cmp( arg2, "actiondesc" ) )
    {
	if (arg3.find("%n") != std::string::npos ||
		arg3.find("%d") != std::string::npos ||
		arg3.find("%l") != std::string::npos)
	{
	   send_to_char( "Illegal characters!\n", ch );
	   return;
	}

	STRFREE( obj->action_desc );
	obj->action_desc = STRALLOC( arg3 );
	if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	{
	   STRFREE(obj->pIndexData->action_desc );
	   obj->pIndexData->action_desc = QUICKLINK( obj->action_desc );
	}
	return;
    }

    if ( !str_cmp( arg2, "long" ) )
    {
	if ( !arg3.empty() )
	{
	   STRFREE( obj->description );
	   obj->description = STRALLOC( arg3 );
	   if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	   {
	      STRFREE(obj->pIndexData->description );
	      obj->pIndexData->description = QUICKLINK( obj->description );
	   }
	   return;
	}
	CHECK_SUBRESTRICTED( ch );
	if ( ch->substate == SUB_REPEATCMD )
	  ch->tempnum = SUB_REPEATCMD;
	else
	  ch->tempnum = SUB_NONE;
	if ( lockobj )
	  ch->spare_ptr = obj;
	else
	  ch->spare_ptr = NULL;
	ch->substate = SUB_OBJ_LONG;
	ch->dest_buf = obj;
	start_editing( ch, obj->description );
	return;
    }

    if ( !str_cmp( arg2, "affect" ) )
    {
		AFFECT_DATA *paf;
		sh_int loc;

		argstr = one_argument( argstr, arg2 );
		if ( arg2.empty() || argstr.empty() )
		{
			send_to_char( "Usage: oset <object> affect <field> <value>\n", ch );
			send_to_char( "Affect Fields:\n", ch );
			send_to_char( "none        strength    dexterity   intelligence  wisdom       constitution\n", ch );
			send_to_char( "sex         level       age         height        weight       force\n", ch );
			send_to_char( "hit         move        credits     experience    armor        hitroll\n", ch );
			send_to_char( "damroll     save_para   save_rod    save_poison   save_breath  save_power\n", ch );
			send_to_char( "charisma    resistant   immune      susceptible   affected     luck\n", ch );
			send_to_char( "backstab    pick        track       steal         sneak        hide\n", ch );
			send_to_char( "detrap      dodge       peek        scan          gouge        search\n", ch );
			send_to_char( "mount       disarm      kick        parry         bash         stun\n", ch );
			send_to_char( "punch       climb       grip        scribe\n", ch );
			return;
		}
		loc = get_atype( arg2 );
		if ( loc < 1 || loc >= MAX_APPLY_TYPE )
		{
			ch_printf( ch, "Unknown field: %s\n", arg2.c_str() );
			return;	
		}
		if ( loc == APPLY_AFFECT )
		{
			argstr = one_argument( argstr, arg3 );
			if (!argstr.empty())
				send_to_char("Only one affect flag allowed per affect, ignoring any more.\n", ch);
			value = get_aflag( arg3 );
			if (value < 0 || value >= AFF_MAX)
			{
				ch_printf(ch, "Unknown flag: %s\n", arg3.c_str());
				return;
			}
		}
		else if ( loc > APPLY_AFFECT && loc < APPLY_WEAPONSPELL )
		{
			argstr = one_argument(argstr, arg3);

			value = get_risflag(arg3);
			if (value < 0 || value >= RIS_MAX)
			{
				ch_printf(ch, "Unknown flag: %s\n", arg3.c_str());
				return;
			}

			if (!argstr.empty())
				send_to_char("Only one resistance flag allowed per affect, ignoring any more.\n", ch);
		}
		else
		{
			argstr = one_argument( argstr, arg3 );
			value = strtoi( arg3 );
		}
		CREATE( paf, AFFECT_DATA, 1 );
		paf->type		= -1;
		paf->duration		= -1;
		paf->location		= loc;
		paf->modifier		= value;
		paf->bitvector		= -1;
		paf->next		= NULL;
		if( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
		{
			if( loc != APPLY_WEARSPELL && loc != APPLY_REMOVESPELL && loc != APPLY_STRIPSN && loc != APPLY_WEAPONSPELL )
			{
			CHAR_DATA *vch;
			OBJ_DATA *eq;

			for( vch = first_char; vch; vch = vch->next )
			{
				for( eq = vch->first_carrying; eq; eq = eq->next_content )
				{
					if( eq->pIndexData == obj->pIndexData && eq->wear_loc != WEAR_NONE )
						affect_modify( vch, paf, TRUE );
				}
			}
			}
			LINK( paf, obj->pIndexData->first_affect, obj->pIndexData->last_affect, next, prev );
		}
		else
			LINK( paf, obj->first_affect, obj->last_affect, next, prev );
		++top_affect;
		send_to_char( "Done.\n", ch );
		return;
    }

    if ( !str_cmp( arg2, "rmaffect" ) )
    {
	AFFECT_DATA *paf;
	sh_int loc, count;
	
	if ( argstr.empty() )
	{
	   send_to_char( "Usage: oset <object> rmaffect <affect#>\n", ch );
	   return;
	}
	loc = strtoi( argstr );
	if ( loc < 1 )
	{
	     send_to_char( "Invalid number.\n", ch );
	     return;	
	}

	count = 0;
	
	if( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	{
		OBJ_INDEX_DATA *pObjIndex;

		pObjIndex = obj->pIndexData;
		for( paf = pObjIndex->first_affect; paf; paf = paf->next )
		{
			if( ++count == loc )
			{
				UNLINK( paf, pObjIndex->first_affect, pObjIndex->last_affect, next, prev );
				if( paf->location != APPLY_WEARSPELL && paf->location != APPLY_REMOVESPELL && paf->location != APPLY_STRIPSN
				&& paf->location != APPLY_WEAPONSPELL )
				{
					CHAR_DATA *vch;
					OBJ_DATA *eq;

					for( vch = first_char; vch; vch = vch->next )
					{
						for( eq = vch->first_carrying; eq; eq = eq->next_content )
						{
						if( eq->pIndexData == pObjIndex && eq->wear_loc != WEAR_NONE )
							affect_modify( vch, paf, FALSE );
						}
					}
				}
				DISPOSE( paf );
				send_to_char( "Removed.\n", ch );
				--top_affect;
				return;
			}
		}
	}
	else
	{
	  for ( paf = obj->first_affect; paf; paf = paf->next )
	  {
		if ( ++count == loc )
		{
		   UNLINK( paf, obj->first_affect, obj->last_affect, next, prev );
		   DISPOSE( paf );
		   send_to_char( "Removed.\n", ch );
		   --top_affect;
		   return;
		}
	  }
	  send_to_char( "Not found.\n", ch );
	  return;
	}
    }

    if ( !str_cmp( arg2, "ed" ) )
    {
	if ( arg3.empty() )
	{
	    send_to_char( "Syntax: oset <object> ed <keywords>\n",
		ch );
	    return;
	}
	CHECK_SUBRESTRICTED( ch );
	if ( obj->timer )
	{
	   send_to_char("It's not safe to edit an extra description on an object with a timer.\nTurn it off first.\n", ch );
	   return;
	}
	if ( obj->item_type == ITEM_PAPER )
	{
	   send_to_char("You can not add an extra description to a note paper at the moment.\n", ch);
	   return;
	}
	if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	  ed = SetOExtraProto( obj->pIndexData, arg3 );
	else
	  ed = SetOExtra( obj, arg3 );
	if ( ch->substate == SUB_REPEATCMD )
	  ch->tempnum = SUB_REPEATCMD;
	else
	  ch->tempnum = SUB_NONE;
	if ( lockobj )
	  ch->spare_ptr = obj;
	else
	  ch->spare_ptr = NULL;
	ch->substate = SUB_OBJ_EXTRA;
	ch->dest_buf = ed;
	start_editing( ch, ed->description );
	return;
    }

    if ( !str_cmp( arg2, "desc" ) )
    {
	CHECK_SUBRESTRICTED( ch );
	if ( obj->timer )
	{
	   send_to_char("It's not safe to edit a description on an object with a timer.\nTurn it off first.\n", ch );
	   return;
	}
	if ( obj->item_type == ITEM_PAPER )
	{
	   send_to_char("You can not add a description to a note paper at the moment.\n", ch);
	   return;
	}
	if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	  ed = SetOExtraProto( obj->pIndexData, obj->name );
	else
	  ed = SetOExtra( obj, obj->name );
	if ( ch->substate == SUB_REPEATCMD )
	  ch->tempnum = SUB_REPEATCMD;
	else
	  ch->tempnum = SUB_NONE;
	if ( lockobj )
	  ch->spare_ptr = obj;
	else
	  ch->spare_ptr = NULL;
	ch->substate = SUB_OBJ_EXTRA;
	ch->dest_buf = ed;
	start_editing( ch, ed->description );
	return;
    }

    
    
    if ( !str_cmp( arg2, "rmed" ) )
    {
	if ( arg3.empty() )
	{
	   send_to_char( "Syntax: oset <object> rmed <keywords>\n", ch );
	   return;
	}
	if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	{
	    if ( DelOExtraProto( obj->pIndexData, arg3 ) )
		send_to_char( "Deleted.\n", ch );
	    else
		send_to_char( "Not found.\n", ch );
	    return;
	}
	if ( DelOExtra( obj, arg3 ) )
	  send_to_char( "Deleted.\n", ch );
	else
	  send_to_char( "Not found.\n", ch );
	return;
    }
    /*
     * save some finger-leather
     */
    if ( !str_cmp( arg2, "ris" ) )
    {
        do_oset( ch, (char*)str_printf("%s affect resistant %s", arg1.c_str(), arg3.c_str()).c_str() );
        do_oset( ch, (char*)str_printf("%s affect immune %s", arg1.c_str(), arg3.c_str()).c_str() );
        do_oset( ch, (char*)str_printf("%s affect susceptible %s", arg1.c_str(), arg3.c_str()).c_str() );
        return;
    }

    if ( !str_cmp( arg2, "r" ) )
    {
        do_oset( ch, (char*)str_printf("%s affect resistant %s", arg1.c_str(), arg3.c_str()).c_str() );
        return;
    }

    if ( !str_cmp( arg2, "i" ) )
    {
        do_oset( ch, (char*)str_printf("%s affect immune %s", arg1.c_str(), arg3.c_str()).c_str() );
        return;
    }
    if ( !str_cmp( arg2, "s" ) )
    {
        do_oset( ch, (char*)str_printf("%s affect susceptible %s", arg1.c_str(), arg3.c_str()).c_str() );
        return;
    }

    if ( !str_cmp( arg2, "ri" ) )
    {
        do_oset( ch, (char*)str_printf("%s affect resistant %s", arg1.c_str(), arg3.c_str()).c_str() );
        do_oset( ch, (char*)str_printf("%s affect immune %s", arg1.c_str(), arg3.c_str()).c_str() );
        return;
    }

    if ( !str_cmp( arg2, "rs" ) )
    {
        do_oset( ch, (char*)str_printf("%s affect resistant %s", arg1.c_str(), arg3.c_str()).c_str() );
        do_oset( ch, (char*)str_printf("%s affect susceptible %s", arg1.c_str(), arg3.c_str()).c_str() );
        return;
    }

    if ( !str_cmp( arg2, "is" ) )
    {
        do_oset( ch, (char*)str_printf("%s affect immune %s", arg1.c_str(), arg3.c_str()).c_str() );
        do_oset( ch, (char*)str_printf("%s affect susceptible %s", arg1.c_str(), arg3.c_str()).c_str() );
        return;
    }

	if ( !str_cmp( arg2, "weapontype" ) )
	{
		size_t new_flag;

		new_flag = get_flag_partial(arg3, obj_flag_table, WEAPON_FIRST, WEAPON_MAX);

		if ( new_flag == BIT_NOTFOUND )
		{
			send_to_char( "Unknown weapon type.\n", ch );
			send_to_char( "\nChoices:\n", ch );
			send_to_char( "   none, lightsaber, vibro-blade, blaster, force pike, bowcaster, bludgeon\n", ch );
			return;
		}
		set_weapon_flag(obj->objflags,new_flag);
		obj->value[3] = static_cast<int>(new_flag - WEAPON_FIRST);
		if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
		{
			set_weapon_flag(obj->pIndexData->objflags, new_flag);
			obj->pIndexData->value[3] = static_cast<int>(new_flag - WEAPON_FIRST);
		}
		return;
	}

    /*
     * Make it easier to set special object values by name than number
     * 						-Thoric
     */
    tmp = -1;
    switch( obj->item_type )
    {
	case ITEM_WEAPON:
	    if ( !str_cmp( arg2, "condition" ) )	tmp = 0;
	    if ( !str_cmp( arg2, "numdamdie" ) )        tmp = 1;
	    if ( !str_cmp( arg2, "sizedamdie" ) )       tmp = 2;
	    if ( !str_cmp( arg2, "charges" ) )          tmp = 4;
	    if ( !str_cmp( arg2, "maxcharges" ) )       tmp = 5;
	    if ( !str_cmp( arg2, "charge" ) )          tmp = 4;
	    if ( !str_cmp( arg2, "maxcharge" ) )       tmp = 5;
	    break;
	case ITEM_BOLT:    
	case ITEM_AMMO:
	    if ( !str_cmp( arg2, "charges" ) )          tmp = 0;
	    if ( !str_cmp( arg2, "charge" ) )          tmp = 0;
	    break;
	case ITEM_BATTERY:
	    if ( !str_cmp( arg2, "charges" ) )          tmp = 0;
	    if ( !str_cmp( arg2, "charge" ) )          tmp = 0;
	    break;
	case ITEM_RAWSPICE:
	case ITEM_SPICE:
	    if ( !str_cmp( arg2, "grade" ) )          tmp = 1;
	    if ( !str_cmp( arg2, "spicetype" ) )
	    {

		value = -1;
		value = get_spice_flag(arg3);
		if ( value < 0 || value >= SPICE_MAX )
		{
		    send_to_char( "Unknown spice type.\n", ch );
		    send_to_char( "\nChoices:\n", ch );
		    send_to_char( "   glitterstim, carsanum, ryll, andris\n", ch );
		    return;
		}
		tmp = 0;
		break;
	    }
	    break;
	case ITEM_CRYSTAL:
	    if ( !str_cmp( arg2, "gemtype" ) )
	    {
		unsigned int x;

		value = -1;
		for ( x = 0; x < sizeof( crystal_table ) / sizeof( crystal_table[0] ) && crystal_table[x] != nullptr; x++ )
		  if ( !str_cmp( arg3, crystal_table[x] ) )
		  {
		    value = x;
		    break;
		  }
		if ( value < 0 )
		{
		    send_to_char( "Unknown gem type.\n", ch );
		    send_to_char( "\nChoices:\n", ch );
		    send_to_char( "   non-adegan, kathracite, relacite, danite, mephite, ponite, illum, corusca\n", ch );
		    return;
		}
		tmp = 0;
		break;
	    }
	    break;
	case ITEM_ARMOR:
	    if ( !str_cmp( arg2, "condition" ) )	tmp = 0;
	    if ( !str_cmp( arg2, "ac" )	)		tmp = 1;
	    break;
	case ITEM_SALVE:
	    if ( !str_cmp( arg2, "slevel"   ) )		tmp = 0;
	    if ( !str_cmp( arg2, "maxdoses" ) )		tmp = 1;
	    if ( !str_cmp( arg2, "doses"    ) )		tmp = 2;
	    if ( !str_cmp( arg2, "delay"    ) )		tmp = 3;
	    if ( !str_cmp( arg2, "spell1"   ) )		tmp = 4;
	    if ( !str_cmp( arg2, "spell2"   ) )		tmp = 5;
	    if ( tmp >=4 && tmp <= 5 )			value = skill_lookup(arg3);
	    break;
	case ITEM_POTION:
	case ITEM_PILL:
	    if ( !str_cmp( arg2, "slevel" ) )		tmp = 0;
	    if ( !str_cmp( arg2, "spell1" ) )		tmp = 1;
	    if ( !str_cmp( arg2, "spell2" ) )		tmp = 2;
	    if ( !str_cmp( arg2, "spell3" ) )		tmp = 3;
	    if ( tmp >=1 && tmp <= 3 )			value = skill_lookup(arg3);
	    break;
	case ITEM_DEVICE:
	    if ( !str_cmp( arg2, "slevel" ) )		tmp = 0;
	    if ( !str_cmp( arg2, "spell" ) )
	    {
	    	tmp = 3;
		value = skill_lookup(arg3);
	    }
	    if ( !str_cmp( arg2, "maxcharges" )	)	tmp = 1;
	    if ( !str_cmp( arg2, "charges" ) )		tmp = 2;
	    break;
	case ITEM_CONTAINER:
	    if ( !str_cmp( arg2, "capacity" ) )		tmp = 0;
	    if ( !str_cmp( arg2, "cflags" ) )		tmp = 1;
	    if ( !str_cmp( arg2, "key" ) )		tmp = 2;
	    break;
	case ITEM_SWITCH:
	case ITEM_LEVER:
	case ITEM_BUTTON:
	    if ( !str_cmp( arg2, "tflags" ) )
	    {
		value = get_trigflag(arg3);
		if ( value < 0 || value >= TRIG_MAX )
		{
		    ch_printf( ch, "Unknown flag: %s\n", arg3.c_str() );
		    return;
		}
	    	tmp = 0;
	    }
	    break;
    }
    if ( tmp >= 0 && tmp <= 5 )
    {
	if ( !can_omodify( ch, obj ) )
	  return;
	obj->value[tmp] = value;
	if ( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
	  obj->pIndexData->value[tmp] = value;
	return;
    }

    /*
     * Generate usage message.
     */
    if ( ch->substate == SUB_REPEATCMD )
    {
	void *saved_dest_buf = ch->dest_buf;
	ch->substate = SUB_NONE;
	interpret( ch, origarg );
	if ( char_died( ch ) )
	    return;
	if ( ch->substate == SUB_NONE
	&&   ch->editor == nullptr
	&&   get_timerptr( ch, TIMER_DO_FUN ) == nullptr
	&&   ch->dest_buf == saved_dest_buf
	&&   ( !ch->desc || ( ch->desc->connected != CON_EDITING && ch->desc->olc == nullptr ) ) )
	{
	    ch->substate = SUB_REPEATCMD;
	    ch->last_cmd = do_oset;
	}
    }
    else
    {
	char empty[] = "";
	do_oset( ch, empty );
    }
    return;
}


/*
 * Obsolete Merc room editing routine
 */
void do_rset( CHAR_DATA *ch, char *argument )
{
    std::string arg1, arg2, arg3;
	std::string argstr = argument;
	ROOM_INDEX_DATA *location;

    smash_tilde( argstr );
    argstr = one_argument( argstr, arg1 );
    argstr = one_argument( argstr, arg2 );
    arg3 = argstr;

    if ( arg1.empty() || arg2.empty() || arg3.empty() )
    {
	send_to_char( "Syntax: rset <location> <field> value\n",	ch );
	send_to_char( "\n",						ch );
	send_to_char( "Field being one of:\n",			ch );
	send_to_char( "  flags <flag> [flag]...\n  sector <number>\n", ch );
	return;
    }

    if ( ( location = find_location( ch, arg1 ) ) == NULL )
    {
	send_to_char( "No such location.\n", ch );
	return;
    }

    if ( !can_rmodify( ch, location ) )
      return;

    /*
     * Set something.
     */
    if ( !str_cmp( arg2, "flags" ) )
    {
        while ( !argstr.empty() )
        {
            argstr = one_argument( argstr, arg3 );
            const size_t flag = get_rflag( arg3 );
            if ( flag >= ROOM_MAX )
                ch_printf( ch, "Unknown flag: %s\n", arg3.c_str() );
            else if ( flag == ROOM_PROTOTYPE && BV_IS_SET( location->room_flags, ROOM_PROTOTYPE ) )
                send_to_char( "Use redit to remove the prototype flag.\n", ch );
            else if ( flag == ROOM_PLR_HOME && get_trust(ch) < LEVEL_SUPREME )
                send_to_char( "If you want to build a player home use the 'empty_home' flag instead.\n", ch );
            else
                BV_TOGGLE_BIT( location->room_flags, flag );
        }
        return;
    }

    if ( !str_cmp( arg2, "sector" ) )
    {
        if ( !is_number( arg3 ) )
        {
            send_to_char( "Value must be numeric.\n", ch );
            return;
        }
        location->sector_type = strtoi( arg3 );
        return;
    }

    /*
     * Generate usage message.
     */
    {
	char empty[] = "";
	do_rset( ch, empty );
    }
    return;
}

/*
 * Returns value 0 - 9 based on directional text.
 */
int get_dir( const std::string &txt )
{
    int edir;
    char c1,c2;

    if ( !str_cmp( txt, "northeast" ) )
      return DIR_NORTHEAST;
    if ( !str_cmp( txt, "northwest" ) )
      return DIR_NORTHWEST;
    if ( !str_cmp( txt, "southeast" ) )
      return DIR_SOUTHEAST;
    if ( !str_cmp( txt, "southwest" ) )
      return DIR_SOUTHWEST;
    if ( !str_cmp( txt, "somewhere" ) )
      return 10;

    c1 = txt[0];
    if ( c1 == '\0' )
      return 0;
    c2 = txt[1];
    edir = 0;
    switch ( c1 )
    {
	  case 'n':
	  switch ( c2 )
	  {
		    default:   edir = 0; break;	/* north */
		    case 'e':  edir = 6; break; /* ne	 */
		    case 'w':  edir = 7; break; /* nw	 */
	  }
	  break;    case '0':  edir = 0; break; /* north */
	  case 'e': case '1':  edir = 1; break; /* east  */
	  case 's':
	  switch ( c2 )
	  {
		    default:   edir = 2; break; /* south */
		    case 'e':  edir = 8; break; /* se	 */
		    case 'w':  edir = 9; break; /* sw	 */
	  }
	  break;    case '2':  edir = 2; break; /* south */
	  case 'w': case '3':  edir = 3; break; /* west	 */
	  case 'u': case '4':  edir = 4; break; /* up	 */
	  case 'd': case '5':  edir = 5; break; /* down	 */
		    case '6':  edir = 6; break; /* ne	 */
		    case '7':  edir = 7; break; /* nw	 */
		    case '8':  edir = 8; break; /* se	 */
		    case '9':  edir = 9; break; /* sw	 */
		    case '?':  edir = 10;break; /* somewhere */
    }
    return edir;
}

char *sprint_reset( CHAR_DATA *ch, RESET_DATA *pReset, sh_int num, bool rlist )
{
    static char buf[MAX_STRING_LENGTH];
    char mobname[MAX_STRING_LENGTH];
    char roomname[MAX_STRING_LENGTH];
    char objname[MAX_STRING_LENGTH];
    static ROOM_INDEX_DATA *room;
    static OBJ_INDEX_DATA *obj, *obj2;
    static MOB_INDEX_DATA *mob;
    int rvnum, n;

    if ( ch->in_room )
      rvnum = ch->in_room->vnum;
    if ( num == 1 )
    {
	room = NULL;
	obj  = NULL;
	obj2 = NULL;
	mob  = NULL;
    }

    switch( pReset->command )
    {
	default:
	  n = snprintf( buf, sizeof(buf), "%2d) *** BAD RESET: %c %d %d %d %d ***\n",
	  			num,
	  			pReset->command,
	  			pReset->extra,
	  			pReset->arg1,
	  			pReset->arg2,
	  			pReset->arg3 );
		if ( n < 0 || n >= (int)sizeof(buf) )
		 	  buf[sizeof(buf)-1] = '\0';
	  break;
	case 'M':
	  mob = get_mob_index( pReset->arg1 );
	  room = get_room_index( pReset->arg3 );
	  if ( mob )
	    SPRINTF( mobname, "%s", mob->player_name );
	  else
	    SPRINTF( mobname, "Mobile: *BAD VNUM*" );
	  if ( room )
	    SPRINTF( roomname, "%s", room->name );
	  else
	    SPRINTF( roomname, "Room: *BAD VNUM*" );
	  n = snprintf( buf, sizeof(buf), "%2d) %s (%d) -> %s (%d) [%d]\n",
	  			num,
	  			mobname,
	  			pReset->arg1,
	  			roomname,
	  			pReset->arg3,
	  			pReset->arg2 );
	  	if ( n < 0 || n >= (int)sizeof(buf) )
			  	  buf[sizeof(buf)-1] = '\0';
	  break; 
	case 'E':
	  if ( !mob )
	      SPRINTF( mobname, "* ERROR: NO MOBILE! *" );
	  if ( (obj = get_obj_index( pReset->arg1 )) == NULL )
	      SPRINTF( objname, "Object: *BAD VNUM*" );
	  else
	      SPRINTF( objname, "%s", obj->name );
	  n = snprintf( buf, sizeof(buf), "%2d) %s (%d) -> %s (%s) [%d]\n",
	  			num,
	  			objname,
	  			pReset->arg1,
	  			mobname,
	  			get_flag_name(wear_locs,pReset->arg3, WEAR_MAX),
	  			pReset->arg2 );
	  	if ( n < 0 || n >= (int)sizeof(buf) )
			  	  buf[sizeof(buf)-1] = '\0';
	  break;
	case 'H':
	  if ( pReset->arg1 > 0
	  &&  (obj = get_obj_index( pReset->arg1 )) == NULL )
	      SPRINTF( objname, "Object: *BAD VNUM*" );
	  else
	  if ( !obj )
	      SPRINTF( objname, "Object: *NULL obj*" );
	  n = snprintf( buf, sizeof(buf), "%2d) Hide %s (%d)\n",
	  			num,
	  			objname,
	  			obj ? obj->vnum : pReset->arg1 );
	  	if ( n < 0 || n >= (int)sizeof(buf) )
			  	  buf[sizeof(buf)-1] = '\0';
	  break;
	case 'G':
	  if ( !mob )
	      SPRINTF( mobname, "* ERROR: NO MOBILE! *" );
	  if ( (obj = get_obj_index( pReset->arg1 )) == NULL )
	      SPRINTF( objname, "Object: *BAD VNUM*" );
	  else
	      SPRINTF( objname, "%s", obj->name );
	  n = snprintf( buf, sizeof(buf), "%2d) %s (%d) -> %s (carry) [%d]\n",
	  			num,
	  			objname,
	  			pReset->arg1,
	  			mobname,
	  			pReset->arg2 );
	  	if ( n < 0 || n >= (int)sizeof(buf) )
			  	  buf[sizeof(buf)-1] = '\0';
	  break;
	case 'O':
	  if ( (obj = get_obj_index( pReset->arg1 )) == NULL )
	      SPRINTF( objname, "Object: *BAD VNUM*" );
	  else
	      SPRINTF( objname, "%s", obj->name );
	  room = get_room_index( pReset->arg3 );
	  if ( !room )
	      SPRINTF( roomname, "Room: *BAD VNUM*" );
	  else
	      SPRINTF( roomname, "%s", room->name );
	  n = snprintf( buf, sizeof(buf), "%2d) (object) %s (%d) -> %s (%d) [%d]\n",
	  			num,
	  			objname,
	  			pReset->arg1,
	  			roomname,
	  			pReset->arg3,
	  			pReset->arg2 );
	  	if ( n < 0 || n >= (int)sizeof(buf) )
			  	  buf[sizeof(buf)-1] = '\0';
	  break;
	case 'P':
	  if ( (obj2 = get_obj_index( pReset->arg1 )) == NULL )
	      SPRINTF( objname, "Object1: *BAD VNUM*" );
	  else
	      SPRINTF( objname, "%s", obj2->name );
	  if ( pReset->arg3 > 0
	  &&  (obj = get_obj_index( pReset->arg3 )) == NULL )
	      SPRINTF( roomname, "Object2: *BAD VNUM*" );
	  else
	  if ( !obj )
	      SPRINTF( roomname, "Object2: *NULL obj*" );
	  else
	      SPRINTF( roomname, "%s", obj->name );
	  n = snprintf( buf, sizeof(buf), "%2d) (Put) %s (%d) -> %s (%d) [%d]\n",
	  			num,
	  			objname,
	  			pReset->arg1,
	  			roomname,
	  			obj ? obj->vnum : pReset->arg3,
	  			pReset->arg2 );
	  	if ( n < 0 || n >= (int)sizeof(buf) )
			  	  buf[sizeof(buf)-1] = '\0';
	  break;
	case 'D':
	  if ( pReset->arg2 < 0 || pReset->arg2 > MAX_DIR+1 )
		pReset->arg2 = 0;
	  if ( (room = get_room_index( pReset->arg1 )) == NULL )
	  {
		SPRINTF( roomname, "Room: *BAD VNUM*" );
		n = snprintf( objname, sizeof(objname), "%s (no exit)",
				dir_name[pReset->arg2] );
		if ( n < 0 || n >= (int)sizeof(objname) )
			objname[sizeof(objname)-1] = '\0';
	  }
	  else
	  {
		SPRINTF( roomname, "%s", room->name );
		n = snprintf( objname, sizeof(objname), "%s%s",
				dir_name[pReset->arg2],
		get_exit(room,pReset->arg2) ? "" : " (NO EXIT!)" );
		if ( n < 0 || n >= (int)sizeof(objname) )
			objname[sizeof(objname)-1] = '\0';
	  }
	  switch( pReset->arg3 )
	  {
	    default:	SPRINTF( mobname, "(* ERROR *)" );	break;
	    case 0:	SPRINTF( mobname, "Open" );		break;
	    case 1:	SPRINTF( mobname, "Close" );		break;
	    case 2:	SPRINTF( mobname, "Close and lock" );	break;
	  }
	  n = snprintf( buf, sizeof(buf), "%2d) %s [%d] the %s [%d] door %s (%d)\n",
	  			num,
	  			mobname,
	  			pReset->arg3,
	  			objname,
	  			pReset->arg2,
	  			roomname,
	  			pReset->arg1 );
	  	if ( n < 0 || n >= (int)sizeof(buf) )
			  	  buf[sizeof(buf)-1] = '\0';
	  break;
	case 'R':
	  if ( (room = get_room_index( pReset->arg1 )) == NULL )
		SPRINTF( roomname, "Room: *BAD VNUM*" );
	  else
		SPRINTF( roomname, "%s", room->name );
	  n = snprintf( buf, sizeof(buf), "%2d) Randomize exits 0 to %d -> %s (%d)\n",
	  			num,
	  			pReset->arg2,
	  			roomname,
	  			pReset->arg1 );
	  	if ( n < 0 || n >= (int)sizeof(buf) )
			  	  buf[sizeof(buf)-1] = '\0';
	  break;
	case 'T':
	  n = snprintf( buf, sizeof(buf), "%2d) TRAP: %d %d %d %d (%s)\n",
	  		num,
			pReset->extra,
			pReset->arg1,
			pReset->arg2,
			pReset->arg3,
			flag_string(pReset->extra, trap_flags) );
			if ( n < 0 || n >= (int)sizeof(buf) )
				buf[sizeof(buf)-1] = '\0';
	  break;
    }
    if ( rlist && (!room || (room && room->vnum != rvnum)) )
	return NULL;
    return buf;
}

void do_redit( CHAR_DATA *ch, char *argument )
{
    std::string arg;
    std::string arg2;
    std::string arg3;
	std::string argstr = argument;
    std::string buf;
    ROOM_INDEX_DATA	*location, *tmp;
    EXTRA_DESCR_DATA	*ed;
    char		dir;
    EXIT_DATA		*xit, *texit;
    size_t		value;
    int			edir, ekey, evnum;
    std::string origarg = argument;
	char buf2[MAX_STRING_LENGTH]; // Used for do_fun command

    if ( !ch->desc || ch->desc->closing || ch->desc->write_failed )
    {
	send_to_char( "You have no descriptor.\n", ch );
	return;
    }

    switch( ch->substate )
    {
		default:
			break;
		case SUB_ROOM_DESC:
			location = (ROOM_INDEX_DATA *) ch->dest_buf;
			if ( !location )
			{
				bug( "redit: sub_room_desc: NULL ch->dest_buf" );
				stop_editing( ch );
				return;
			}
			STRFREE( location->description );
			location->description = copy_buffer( ch );
			stop_editing( ch );
			ch->substate = ch->tempnum;
			olc_set_dirty(ch);
			return;
		case SUB_ROOM_EXTRA:
			ed = (EXTRA_DESCR_DATA *) ch->dest_buf;
			if ( !ed )
			{
				bug( "redit: sub_room_extra: NULL ch->dest_buf" );
				stop_editing( ch );
				return;
			}
			STRFREE( ed->description );
			ed->description = copy_buffer( ch );
			stop_editing( ch );
			ch->substate = ch->tempnum;
			return;
    }

    location = ch->in_room;

    smash_tilde( argstr );
    argstr = one_argument( argstr, arg );
    if ( ch->substate == SUB_REPEATCMD )
    {
	if ( arg.empty() )
	{
	    char empty[] = "";
	    do_rstat( ch, empty );
	    return;
	}
	if ( !str_cmp( arg, "done" ) || !str_cmp( arg, "off" ) )
	{
	    send_to_char( "Redit mode off.\n", ch );
	    if ( ch->pcdata && ch->pcdata->subprompt )
		STRFREE( ch->pcdata->subprompt );
	    ch->substate = SUB_NONE;
	    ch->dest_buf = NULL;
	    return;
	}
    }
    if ( arg.empty() || !str_cmp( arg, "?" ) )
    {
	if ( ch->substate == SUB_REPEATCMD )
	  send_to_char( "Syntax: <field> value\n",			ch );
	else
	  send_to_char( "Syntax: redit <field> value\n",		ch );
	send_to_char( "\n",						ch );
	send_to_char( "Field being one of:\n",			ch );
	send_to_char( "  name desc ed rmed\n",			ch );
	send_to_char( "  exit bexit exdesc exflags exname exkey\n",	ch );
	send_to_char( "  flags sector teledelay televnum tunnel\n",	ch );
	send_to_char( "  rlist exdistance\n",				ch );
	return;
    }

    if ( !can_rmodify( ch, location ) )
      return;

/*
    if ( !str_cmp( arg, "on" ) )
    {
	send_to_char( "Redit mode on.\n", ch );
	ch->substate = SUB_REPEATCMD;
	if ( ch->pcdata )
	{
	   if ( ch->pcdata->subprompt )
		STRFREE( ch->pcdata->subprompt );
	   ch->pcdata->subprompt = STRALLOC( "<&CRedit &W#%r&w> %i" );
	}
	return;
    }
*/

    if ( !str_cmp( arg, "substate" ) )
    {
	  argstr = one_argument( argstr, arg2);
          if( !str_cmp( arg2, "north" )  )
	  {
               ch->inter_substate = SUB_NORTH; 
	       return;
	  }
          if( !str_cmp( arg2, "east" )  )
	  {
               ch->inter_substate = SUB_EAST; 
	       return;
	  }
          if( !str_cmp( arg2, "south" )  )
	  {
               ch->inter_substate = SUB_SOUTH; 
	       return;
	  }
          if( !str_cmp( arg2, "west" )  )
	  {
               ch->inter_substate = SUB_WEST; 
	       return;
	  }
          if( !str_cmp( arg2, "up" )  )
	  {
               ch->inter_substate = SUB_UP; 
	       return;
	  }
          if( !str_cmp( arg2, "down" )  )
	  {
               ch->inter_substate = SUB_DOWN; 
	       return;
	  }
          send_to_char( " unrecognized substate in redit\n", ch);
	  return;
    }


    if ( !str_cmp( arg, "name" ) )
    {
	if ( argstr.empty() )
	{
	   send_to_char( "Set the room name.  A very brief single line room description.\n", ch );
	   send_to_char( "Usage: redit name <Room summary>\n", ch );
	   return;
	}
	STRFREE( location->name );
	location->name = STRALLOC( argstr );
	return;
    }

    if ( !str_cmp( arg, "desc" ) )
    {
	CHECK_SUBRESTRICTED( ch );
	if ( ch->substate == SUB_REPEATCMD )
	  ch->tempnum = SUB_REPEATCMD;
	else
	  ch->tempnum = SUB_NONE;
	ch->substate = SUB_ROOM_DESC;
	ch->dest_buf = location;
	start_editing( ch, location->description );
	return;
    }

    if ( !str_cmp( arg, "tunnel" ) )
    {
	if ( argstr.empty() )
	{
	   send_to_char( "Set the maximum characters allowed in the room at one time. (0 = unlimited).\n", ch );
	   send_to_char( "Usage: redit tunnel <value>\n", ch );
	   return;
	}
	location->tunnel = URANGE( 0, strtoi(argstr), 1000 );
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg, "ed" ) )
    {
	if ( argstr.empty() )
	{
	   send_to_char( "Create an extra description.\n", ch );
	   send_to_char( "You must supply keyword(s).\n", ch );
	   return;
	}
	CHECK_SUBRESTRICTED( ch );
	ed = SetRExtra( location, argstr );
	if ( ch->substate == SUB_REPEATCMD )
	  ch->tempnum = SUB_REPEATCMD;
	else
	  ch->tempnum = SUB_NONE;
	ch->substate = SUB_ROOM_EXTRA;
	ch->dest_buf = ed;
	start_editing( ch, ed->description );
	return;
    }

    if ( !str_cmp( arg, "rmed" ) )
    {
	if ( argstr.empty() )
	{
	   send_to_char( "Remove an extra description.\n", ch );
	   send_to_char( "You must supply keyword(s).\n", ch );
	   return;
	}
	if ( DelRExtra( location, argstr ) )
	  send_to_char( "Deleted.\n", ch );
	else
	  send_to_char( "Not found.\n", ch );
	return;
    }

    if ( !str_cmp( arg, "rlist" ) )
    {
	RESET_DATA *pReset;
	char *bptr;
	AREA_DATA *tarea;
	sh_int num;

	tarea = location->area;
	if ( !tarea->first_reset )
	{
	    send_to_char( "This area has no resets to list.\n", ch );
	    return;
	}
	num = 0;
	for ( pReset = tarea->first_reset; pReset; pReset = pReset->next )
	{
	    num++;
	    if ( (bptr = sprint_reset( ch, pReset, num, TRUE )) == NULL )
	      continue;
	    send_to_char( bptr, ch );
	}
	return;
    }

    if ( !str_cmp( arg, "flags" ) )
    {
	if ( argstr.empty() )
	{
	   send_to_char( "Toggle the room flags.\n", ch );
	   send_to_char( "Usage: redit flags <flag> [flag]...\n", ch );
           send_to_char( "\nPossible Flags: \n", ch );
           send_to_char( "dark, nomob, indoors, nomagic, bank,\n", ch );
           send_to_char( "private, safe, petshop, norecall, donation, nodropall, silence,\n", ch );
           send_to_char( "logspeach, nodrop, clanstoreroom, plr_home, empty_home, teleport\n", ch );
           send_to_char( "nofloor, prototype, refinery, factory, recruit\n", ch );
           send_to_char( "spacecraft, auction, no_drive, can_land, can_fly, hotel\n", ch );                                               
           return;
	}
	while ( !argstr.empty() )
	{
	   argstr = one_argument( argstr, arg2 );
	   value = get_rflag( arg2 );
	   if ( value == BIT_NOTFOUND || value >= ROOM_MAX )
	     ch_printf( ch, "Unknown flag: %s\n", arg2.c_str() );
	   else if ( value == ROOM_PLR_HOME && get_trust(ch) < LEVEL_SUPREME )
	       send_to_char( "If you want to build a player home use the 'empty_home' flag instead.\n", ch );
	   else
	   {
	       BV_TOGGLE_BIT( location->room_flags, value );
	   }
	}
	return;
    }

    if ( !str_cmp( arg, "teledelay" ) )
    {
	if ( argstr.empty() )
	{
	   send_to_char( "Set the delay of the teleport. (0 = off).\n", ch );
	   send_to_char( "Usage: redit teledelay <value>\n", ch );
	   return;
	}
	location->tele_delay = strtoi( argstr );
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg, "televnum" ) )
    {
	if ( argstr.empty() )
	{
	   send_to_char( "Set the vnum of the room to teleport to.\n", ch );
	   send_to_char( "Usage: redit televnum <vnum>\n", ch );
	   return;
	}
	location->tele_vnum = strtoi( argstr );
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg, "sector" ) )
    {
	if ( argstr.empty() )
	{
	   send_to_char( "Set the sector type.\n", ch );
	   send_to_char( "Usage: redit sector <value>\n", ch );
           send_to_char( "\nSector Values:\n", ch );
           send_to_char( "0:dark, 1:city, 2:field, 3:forest, 4:hills, 5:mountain, 6:water_swim\n", ch );
           send_to_char( "7:water_noswim, 8:underwater, 9:air, 10:desert, 11:unkown, 12:oceanfloor, 13:underground\n", ch );
                                 
	   return;
	}
	location->sector_type = strtoi( argstr );
	if ( location->sector_type < 0 || location->sector_type >= SECT_MAX )
	{
	  location->sector_type = 1;
	  send_to_char( "Out of range\n.", ch ); 
	}
	else
	  send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg, "exkey" ) )
    {
	argstr = one_argument( argstr, arg2 );
	argstr = one_argument( argstr, arg3 );
	if ( arg2[0] == '\0' || arg3[0] == '\0' )
	{
	   send_to_char( "Usage: redit exkey <dir> <key vnum>\n", ch );
	   return;
	}
	if ( arg2[0] == '#' )
	{
	   edir = std::atoi(arg2.c_str() + 1);
	   xit = get_exit_num( location, edir );
	}
	else
	{
	   edir = get_dir( arg2 );
	   xit = get_exit( location, edir );
	}
	ekey = strtoi( arg3 );
	if ( !xit )
	{
	   send_to_char( "No exit in that direction.  Use 'redit exit ...' first.\n", ch );
	   return;
	}
	xit->key = ekey;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg, "exname" ) )
    {
	argstr = one_argument( argstr, arg2 );
	if ( arg2.empty() )
	{
	   send_to_char( "Change or clear exit keywords.\n", ch );
	   send_to_char( "Usage: redit exname <dir> [keywords]\n", ch );
	   return;
	}
	if ( arg2[0] == '#' )
	{
	   edir = std::atoi( arg2.c_str() + 1 );
	   xit = get_exit_num( location, edir );
	}
	else
	{
	   edir = get_dir( arg2 );
	   xit = get_exit( location, edir );
	}
	if ( !xit )
	{
	   send_to_char( "No exit in that direction.  Use 'redit exit ...' first.\n", ch );
	   return;
	}
	STRFREE( xit->keyword );
	xit->keyword = STRALLOC( argstr );
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg, "exflags" ) )
    {
	if ( argstr.empty() )
	{
	   send_to_char( "Toggle or display exit flags.\n", ch );
	   send_to_char( "Usage: redit exflags <dir> <flag> [flag]...\n", ch );
           send_to_char( "\nExit flags:\n", ch );
           send_to_char( "isdoor, closed, locked, can_look, searchable, can_leave, can_climb,\n", ch );
           send_to_char( "nopassdoor, secret, pickproof, fly, climb, dig, window, auto, can_enter\n", ch );
           send_to_char( "hidden, no_mob, bashproof, bashed, wilderness\n", ch );
                                            
	   return;
	}
	argstr = one_argument( argstr, arg2 );
	if ( arg2[0] == '#' )
	{
	   edir = std::atoi( arg2.c_str() + 1 );
	   xit = get_exit_num( location, edir );
	}
	else
	{
	   edir = get_dir( arg2 );
	   xit = get_exit( location, edir );
	}
	if ( !xit )
	{
	   send_to_char( "No exit in that direction.  Use 'redit exit ...' first.\n", ch );
	   return;
	}
	if ( argstr.empty() )
	{
	   buf = str_printf("Flags for exit direction: %d  Keywords: %s  Key: %d\n[ ",
	   	xit->vdir, xit->keyword, xit->key );
	   for ( value = 0; value <= MAX_EXFLAG && ex_flags[value] != nullptr; value++ )
	   {
		if ( IS_SET( xit->exit_info, 1U << value ) )
		{
		    buf += ex_flags[value];
		    buf += " ";
		}
	   }
	   buf += "]\n";
	   send_to_char( buf, ch );
	   return;
	}
	while ( !argstr.empty() )
	{
	   argstr = one_argument( argstr, arg2 );
	   int exval = get_exflag( arg2 );
	   if ( exval < 0 || exval > MAX_EXFLAG )
	     ch_printf( ch, "Unknown flag: %s\n", arg2.c_str() );
	   else
	     TOGGLE_BIT( xit->exit_info, 1U << exval );
	}
	return;
    }



    if ( !str_cmp( arg, "ex_flags" ) )
    {
	argstr = one_argument( argstr, arg2 );
        switch(ch->inter_substate)
	{
           case SUB_EAST : dir = 'e'; edir = 1; break;
           case SUB_WEST : dir = 'w'; edir = 3; break;
           case SUB_SOUTH: dir = 's'; edir = 2; break;
           case SUB_UP   : dir = 'u'; edir = 4; break;
           case SUB_DOWN : dir = 'd'; edir = 5; break;
	   default:
           case SUB_NORTH: dir = 'n'; edir = 0; break;
	}

	int exval = get_exflag(arg2);
        if ( exval < 0 || exval > MAX_EXFLAG )
	{
           send_to_char("Bad exit flag. \n", ch);
	   return;
	}
	if ( (xit = get_exit(location,edir)) == NULL )
	{ 
	   SPRINTF(buf2,"exit %c 1",dir);
	   do_redit(ch,buf2);
	   xit = get_exit(location,edir);
	}     
	if ( !xit )
	   return;
	TOGGLE_BIT( xit->exit_info, 1U << exval );
	return;
    }


    if ( !str_cmp( arg, "ex_to_room" ) )
    {
	argstr = one_argument( argstr, arg2 );
        switch(ch->inter_substate)
	{
           case SUB_EAST : dir = 'e'; edir = 1; break;
           case SUB_WEST : dir = 'w'; edir = 3; break;
           case SUB_SOUTH: dir = 's'; edir = 2; break;
           case SUB_UP   : dir = 'u'; edir = 4; break;
           case SUB_DOWN : dir = 'd'; edir = 5; break;
	   default:
           case SUB_NORTH: dir = 'n'; edir = 0; break;
	}
	evnum = strtoi(arg2);
	if ( evnum < 1 || evnum > 2097152000 )
	{
	    send_to_char( "Invalid room number.\n", ch );
	    return;
	}
	if ( (tmp = get_room_index( evnum )) == NULL )
	{
	    send_to_char( "Non-existant room.\n", ch );
	    return;
	}
	if ( (xit = get_exit(location,edir)) == NULL )
	{ 
	   SPRINTF(buf2,"exit %c 1",dir);
	   do_redit(ch,buf2);
	   xit = get_exit(location,edir);
	}     
	if ( !xit )
	   return;
	xit->vnum = evnum;
	return;
    }

    if ( !str_cmp( arg, "ex_key" ) )
    {
	argstr = one_argument( argstr, arg2 );
        switch(ch->inter_substate)
	{
           case SUB_EAST : dir = 'e'; edir = 1; break;
           case SUB_WEST : dir = 'w'; edir = 3; break;
           case SUB_SOUTH: dir = 's'; edir = 2; break;
           case SUB_UP   : dir = 'u'; edir = 4; break;
           case SUB_DOWN : dir = 'd'; edir = 5; break;
	   default:
           case SUB_NORTH: dir = 'n'; edir = 0; break;
	}
	if ( (xit = get_exit(location,edir)) == NULL )
	{ 
	   SPRINTF(buf2,"exit %c 1",dir);
	   do_redit(ch,buf2);
	   xit = get_exit(location,edir);
	}     
	if ( !xit )
	   return;
	xit->key = strtoi( arg2 );
	return;
    }

    if ( !str_cmp( arg, "ex_exdesc" ) )  
    {
        switch(ch->inter_substate)
	{
           case SUB_EAST : dir = 'e'; edir = 1; break;
           case SUB_WEST : dir = 'w'; edir = 3; break;
           case SUB_SOUTH: dir = 's'; edir = 2; break;
           case SUB_UP   : dir = 'u'; edir = 4; break;
           case SUB_DOWN : dir = 'd'; edir = 5; break;
	   default:
           case SUB_NORTH: dir = 'n'; edir = 0; break;
	}
	if ( (xit = get_exit(location, edir)) == NULL )
	{ 
	   do_redit(ch,(char*)str_printf("exit %c 1",dir).c_str());
	}     
	do_redit(ch,(char*)str_printf("exdesc %c %s",dir,argstr.c_str()).c_str());
	return;
    }

    if ( !str_cmp( arg, "ex_keywords" ) )  /* not called yet */
    {
        switch(ch->inter_substate)
	{
           case SUB_EAST : dir = 'e'; edir = 1; break;
           case SUB_WEST : dir = 'w'; edir = 3; break;
           case SUB_SOUTH: dir = 's'; edir = 2; break;
           case SUB_UP   : dir = 'u'; edir = 4; break;
           case SUB_DOWN : dir = 'd'; edir = 5; break;
	   default:
           case SUB_NORTH: dir = 'n'; edir = 0; break;
	}
	if ( (xit = get_exit(location, edir)) == NULL )
	{ 
	   do_redit(ch,(char*)str_printf("exit %c 1",dir).c_str());
	   if ( (xit = get_exit(location, edir)) == NULL )
	     return;
	}     
	{
	    std::string updated = (xit->keyword && xit->keyword[0] != '\0')
	        ? str_printf("%s %s", xit->keyword, argstr.c_str())
	        : argstr;
	    if ( xit->keyword )
	        STRFREE( xit->keyword );
	    xit->keyword = STRALLOC( updated );
	}
	return;
    }

    if ( !str_cmp( arg, "exit" ) )
    {
	bool addexit, numnotdir;

	argstr = one_argument( argstr, arg2 );
	argstr = one_argument( argstr, arg3 );
	if ( arg2.empty() )
	{
	    send_to_char( "Create, change or remove an exit.\n", ch );
	    send_to_char( "Usage: redit exit <dir> [room] [flags] [key] [keywords]\n", ch );
	    return;
	}
	addexit = numnotdir = FALSE;
	switch( arg2[0] )
	{
	    default:	edir = get_dir(arg2);			  break;
	    case '+':	edir = get_dir(arg2.substr(1));	addexit = TRUE;	  break;
	    case '#':	edir = std::atoi(arg2.c_str() + 1);	numnotdir = TRUE; break;  
	}
	if ( arg3.empty() )
	    evnum = 0;
	else
	    evnum = strtoi( arg3 );
	if ( numnotdir )
	{
	    if ( (xit = get_exit_num(location, edir)) != NULL )
	      edir = xit->vdir;
	}
	else
	    xit = get_exit(location, edir);
	if ( !evnum )
	{
	    if ( xit )
	    {
			extract_exit(location, xit);
			send_to_char( "Exit removed.\n", ch );
			return;
	    }
	    send_to_char( "No exit in that direction.\n", ch );
	    return;
	}
	if ( evnum < 1 || evnum > 2097152000 )
	{
	    send_to_char( "Invalid room number.\n", ch );
	    return;
	}
	if ( (tmp = get_room_index( evnum )) == NULL )
	{
	    send_to_char( "Non-existant room.\n", ch );
	    return;
	}
	if ( get_trust(ch) <= LEVEL_IMMORTAL && tmp->area != location->area )
	{
	    send_to_char( "You can't make an exit to that room.\n", ch );
	    return;
	}
	if ( addexit || !xit )
	{
	    if ( numnotdir )
	    {
		send_to_char( "Cannot add an exit by number, sorry.\n", ch );
		return;
	    }
	    if ( addexit && xit && get_exit_to(location, edir, tmp->vnum) )
	    {
		send_to_char( "There is already an exit in that direction leading to that location.\n", ch );
		return;
	    }
	    xit = make_exit( location, tmp, edir );
	    xit->keyword		= STRALLOC( "" );
	    xit->description		= STRALLOC( "" );
	    xit->key			= -1;
	    xit->exit_info		= 0;
	    act( AT_IMMORT, "$n reveals a hidden passage!", ch, NULL, NULL, TO_ROOM );
	}
	else
	    act( AT_IMMORT, "Something is different...", ch, NULL, NULL, TO_ROOM );
	if ( xit->to_room != tmp )
	{
	    xit->to_room = tmp;
	    xit->vnum = evnum;
	    texit = get_exit_to( xit->to_room, rev_dir[edir], location->vnum );
	    if ( texit )
	    {
		texit->rexit = xit;
		xit->rexit = texit;
	    }
	}
	argstr = one_argument( argstr, arg3 );
	if ( !arg3.empty() )
	    xit->exit_info = strtoi( arg3 );
	if ( !argstr.empty() )
	{
	    one_argument( argstr, arg3 );
	    ekey = strtoi( arg3 );
	    if ( ekey != 0 || arg3[0] == '0' )
	    {
		argstr = one_argument( argstr, arg3 );
		xit->key = ekey;
	    }
	    if ( !argstr.empty() )
	    {
		STRFREE( xit->keyword );
		xit->keyword = STRALLOC( argstr );
	    }
	}
	send_to_char( "Done.\n", ch );
	return;
    }

    /*
     * Twisted and evil, but works				-Thoric
     * Makes an exit, and the reverse in one shot.
     */
    if ( !str_cmp( arg, "bexit" ) )
    {
	EXIT_DATA *rxit;
	char tmpcmd[MAX_INPUT_LENGTH]; // Used for do_fun command
	ROOM_INDEX_DATA *tmploc;
	int vnum, exnum;
	char rvnum[MAX_INPUT_LENGTH];
	bool numnotdir;

	argstr = one_argument( argstr, arg2 );
	argstr = one_argument( argstr, arg3 );
	if ( arg2.empty() )
	{
	    send_to_char( "Create, change or remove a two-way exit.\n", ch );
	    send_to_char( "Usage: redit bexit <dir> [room] [flags] [key] [keywords]\n", ch );
	    return;
	}
	numnotdir = FALSE;
	switch( arg2[0] )
	{
	    default:
		edir = get_dir( arg2 );
		break;
	    case '#':
		numnotdir = TRUE;
		edir = strtoi(arg2.substr(1));
		break;
	    case '+':
		edir = get_dir( arg2.substr(1) );
		break;
	}
	tmploc = location;
	exnum = edir;
	if ( numnotdir )
	{
	    xit = get_exit_num(tmploc, edir);
	    if ( !xit )
	    {
	        send_to_char( "No exit with that number.\n", ch );
	        return;
	    }
	    edir = xit->vdir;
	}
	else
	    xit = get_exit(tmploc, edir);
	if ( edir < DIR_NORTH || edir > DIR_SOMEWHERE )
	{
	    send_to_char( "Invalid exit direction.\n", ch );
	    return;
	}
	const char* reverse_direction = dir_name[rev_dir[edir]];
	rxit = NULL;
	vnum = 0;
	rvnum[0] = '\0';
	if ( xit )
	{
	    vnum = xit->vnum;
	    if ( !arg3.empty() )
	      SPRINTF( rvnum, "%d", tmploc->vnum );
	    if ( xit->to_room )
	      rxit = get_exit(xit->to_room, rev_dir[edir]);
	    else
	      rxit = NULL;
	}
	int n = snprintf( tmpcmd, sizeof(tmpcmd), "exit %s %s %s", arg2.c_str(), arg3.c_str(), argstr.c_str() );
	if ( n < 0 || n >= static_cast<int>(sizeof(tmpcmd)) )
	{
	    send_to_char( "Exit command is too long.\n", ch );
	    return;
	}
	// The reverse command uses two room numbers and a direction in addition to the arguments.
	const int reverse_vnum = rxit ? vnum : (arg3.empty() ? vnum : strtoi(arg3));
	if ( reverse_vnum && argstr.size() + str_printf( "%d redit exit %s %d ",
	         reverse_vnum, reverse_direction, tmploc->vnum ).size() >= sizeof(tmpcmd) )
	{
	    send_to_char( "Reverse exit command is too long.\n", ch );
	    return;
	}
	do_redit( ch, tmpcmd );
	if ( numnotdir )
	  xit = get_exit_num(tmploc, exnum);
	else
	  xit = get_exit(tmploc, edir);
	if ( !rxit && xit )
	{
	    vnum = xit->vnum;
	    if ( !arg3.empty() )
	      SPRINTF( rvnum, "%d", tmploc->vnum );
	    if ( xit->to_room )
	      rxit = get_exit(xit->to_room, rev_dir[edir]);
	    else
	      rxit = NULL;
	}
	if ( vnum )
	{
	    n = snprintf( tmpcmd, sizeof(tmpcmd), "%d redit exit %s %s %s",
				vnum,
				reverse_direction,
				rvnum,
				argstr.c_str() );
	    if ( n < 0 || n >= static_cast<int>(sizeof(tmpcmd)) )
	    {
		send_to_char( "Reverse exit command is too long.\n", ch );
		return;
	    }
	    do_at( ch, tmpcmd );
	}
	return;
    }

    if ( !str_cmp( arg, "exdistance" ) )
    {
	argstr = one_argument( argstr, arg2 );
	if ( arg2.empty() )
	{
	   send_to_char( "Set the distance (in rooms) between this room, and the destination room.\n", ch );
	   send_to_char( "Usage: redit exdistance <dir> [distance]\n", ch );
	   return;
	}
	if ( arg2[0] == '#' )
	{
	   edir = std::atoi(arg2.c_str() + 1);
	   xit = get_exit_num( location, edir );
	}
	else
	{
	   edir = get_dir( arg2 );
	   xit = get_exit( location, edir );
	}
	if ( xit )
	{
	   xit->distance = URANGE( 1, strtoi(argstr), 50 );
	   send_to_char( "Done.\n", ch );
	   return;
	}
	send_to_char( "No exit in that direction.  Use 'redit exit ...' first.\n", ch );
	return;
    }

    if ( !str_cmp( arg, "exdesc" ) )
    {
	argstr = one_argument( argstr, arg2 );
	if ( arg2.empty() )
	{
	   send_to_char( "Create or clear a description for an exit.\n", ch );
	   send_to_char( "Usage: redit exdesc <dir> [description]\n", ch );
	   return;
	}
	if ( arg2[0] == '#' )
	{
	   edir = std::atoi(arg2.c_str() + 1);
	   xit = get_exit_num( location, edir );
	}
	else
	{
	   edir = get_dir( arg2 );
	   xit = get_exit( location, edir );
	}
	if ( xit )
	{
	   STRFREE( xit->description );
	   if ( argstr.empty() )
	     xit->description = STRALLOC( "" );
	   else
	   {
	     xit->description = STRALLOC( str_printf("%s\n", argstr.c_str()) );
	   }
	   send_to_char( "Done.\n", ch );
	   return;
	}
	send_to_char( "No exit in that direction.  Use 'redit exit ...' first.\n", ch );
	return;
    }

    /*
     * Generate usage message.
     */
    if ( ch->substate == SUB_REPEATCMD )
    {
	void *saved_dest_buf = ch->dest_buf;
	ch->substate = SUB_NONE;
	interpret( ch, origarg );
	if ( char_died( ch ) )
	    return;
	if ( ch->substate == SUB_NONE
	&&   ch->editor == nullptr
	&&   get_timerptr( ch, TIMER_DO_FUN ) == nullptr
	&&   ch->dest_buf == saved_dest_buf
	&&   ( !ch->desc || ( ch->desc->connected != CON_EDITING && ch->desc->olc == nullptr ) ) )
	{
	    ch->substate = SUB_REPEATCMD;
	    ch->last_cmd = do_redit;
	}
    }
    else
    {
	char empty[] = "";
	do_redit( ch, empty );
    }
    return;
}

void do_ocreate( CHAR_DATA *ch, char *argument )
{
    std::string arg;
    std::string arg2;
	std::string argstr = argument;
    OBJ_INDEX_DATA	*pObjIndex;
    OBJ_DATA		*obj;
    int			 vnum, cvnum;

    if ( IS_NPC(ch) )
    {
	send_to_char( "Mobiles cannot create.\n", ch );
	return;
    }

    argstr = one_argument( argstr, arg );

    vnum = is_number( arg ) ? strtoi( arg ) : -1;

    if ( vnum == -1 || argstr.empty() )
    {
	send_to_char( "Usage: ocreate <vnum> [copy vnum] <item name>\n", ch );
	return;
    }

    if ( vnum < 1 || vnum > 2097152000 )
    {
	send_to_char( "Bad number.\n", ch );
	return;
    }

    one_argument( argstr, arg2 );
    cvnum = strtoi( arg2 );
    if ( cvnum != 0 )
      argstr = one_argument( argstr, arg2 );
    if ( cvnum < 1 )
      cvnum = 0;

    if ( get_obj_index( vnum ) )
    {
	send_to_char( "An object with that number already exists.\n", ch );
	return;
    }    

    if ( IS_NPC( ch ) )
      return;
    if ( get_trust( ch ) <= LEVEL_IMMORTAL )
    {
	AREA_DATA *pArea;

	if ( !ch->pcdata || !(pArea=ch->pcdata->area) )
	{
	  send_to_char( "You must have an assigned area to create objects.\n", ch );
	  return;
	}
	if ( vnum < pArea->low_o_vnum
	||   vnum > pArea->hi_o_vnum )
	{
	  send_to_char( "That number is not in your allocated range.\n", ch );
	  return;
	}
    }

    if( cvnum == vnum )
      send_to_char( "The vnums must be different!\n", ch );

	if( !is_valid_vnum( vnum, VCHECK_OBJ ) )
	{
		ch_printf( ch, "Sorry, %d is not a valid vnum!\n", vnum );
		return;
	}

    pObjIndex = make_object( ch->game, vnum, cvnum, argstr );
    if ( !pObjIndex )
    {
	send_to_char( "Error.\n", ch );
	log_string( "do_ocreate: make_object failed." );
	return;
    }
    obj = create_object( pObjIndex, get_trust(ch) );
    obj_to_char( obj, ch );
    act( AT_IMMORT, "$n makes some ancient arcane gestures, and opens $s hands to reveal $p!", ch, obj, NULL, TO_ROOM );
    act( AT_IMMORT, "You make some ancient arcane gestures, and open your hands to reveal $p!", ch, obj, NULL, TO_CHAR );
}

void do_mcreate( CHAR_DATA *ch, char *argument )
{
    std::string arg;
    std::string arg2;
	std::string argstr = argument;
    MOB_INDEX_DATA	*pMobIndex;
    CHAR_DATA		*mob;
    int			 vnum, cvnum;

    if ( IS_NPC(ch) )
    {
	send_to_char( "Mobiles cannot create.\n", ch );
	return;
    }

    argstr = one_argument( argstr, arg );
    
    vnum = is_number( arg ) ? strtoi( arg ) : -1;

    if ( vnum == -1 || argstr.empty() )
    {
	send_to_char( "Usage: mcreate <vnum> [cvnum] <mobile name>\n", ch );
	return;
    }

    if ( vnum < 1 || vnum > 2097152000 )
    {
	send_to_char( "Bad number.\n", ch );
	return;
    }

    one_argument( argstr, arg2 );
    cvnum = strtoi( arg2 );
    if ( cvnum != 0 )
      argstr = one_argument( argstr, arg2 );
    if ( cvnum < 1 )
      cvnum = 0;

    if ( get_mob_index( vnum ) )
    {
	send_to_char( "A mobile with that number already exists.\n", ch );
	return;
    }    

    if ( IS_NPC( ch ) )
      return;
    if ( get_trust( ch ) <= LEVEL_IMMORTAL )
    {
	AREA_DATA *pArea;

	if ( !ch->pcdata || !(pArea=ch->pcdata->area) )
	{
	  send_to_char( "You must have an assigned area to create mobiles.\n", ch );
	  return;
	}
	if ( vnum < pArea->low_m_vnum
	||   vnum > pArea->hi_m_vnum )
	{
	  send_to_char( "That number is not in your allocated range.\n", ch );
	  return;
	}
    }

	if( !is_valid_vnum( vnum, VCHECK_MOB ) )
	{
		ch_printf( ch, "Sorry, %d is not a valid vnum!\n", vnum );
		return;
	}

    pMobIndex = make_mobile( ch->game,vnum, cvnum, argstr );
    if ( !pMobIndex )
    {
	send_to_char( "Error.\n", ch );
	log_string( "do_mcreate: make_mobile failed." );
	return;
    }
	if ( !ch->game )
	{
		send_to_char( "You must be in a game to invoke a mobile.\n", ch );
		return;
	}
    mob = create_mobile( ch->game, pMobIndex );
    char_to_room( mob, ch->in_room );
    act( AT_IMMORT, "$n waves $s arms about, and $N appears at $s command!", ch, NULL, mob, TO_ROOM );
    act( AT_IMMORT, "You wave your arms about, and $N appears at your command!", ch, NULL, mob, TO_CHAR );
}

#define MAX_BUFFER_LINES 48

static inline std::string editor_line_to_string(const char *s)
{
    return s ? std::string(s) : std::string();
}

static inline void editor_store_line(char *dest, const std::string& src)
{
    constexpr size_t EDIT_LINE_SIZE = MAX_EDITOR_LINE_LEN;

    if (!dest)
        return;

    size_t len = src.size();
    if (len > EDIT_LINE_SIZE - 1)
        len = EDIT_LINE_SIZE - 1;

    std::memcpy(dest, src.c_str(), len);
    dest[len] = '\0';
}

//Needed a one_argument equivalent that doesn't lowercase everything - DV 4-11-26
static std::string parse_quoted_token(std::string& s)
{
    while (!s.empty() && s[0] == ' ')
        s.erase(0, 1);

    if (s.empty())
        return "";

    if (s[0] == '"' || s[0] == '\'')
    {
        char quote = s[0];
        size_t end = s.find(quote, 1);
        if (end == std::string::npos)
        {
            std::string out = s.substr(1);
            s.clear();
            return out;
        }

        std::string out = s.substr(1, end - 1);
        s = s.substr(end + 1);
        while (!s.empty() && s[0] == ' ')
            s.erase(0, 1);
        return out;
    }

    std::string out;
    s = one_argument(s, out);
    return out;
}

/*
 * Simple but nice and handle line editor.            -Thoric
 */
static void update_editor_size(EDITOR_DATA* edit)
{
    edit->size = 0;
    for (int i = 0; i < edit->numlines; ++i)
    {
        const size_t length = strlen(edit->line[i]);
        edit->size += length && edit->line[i][length - 1] == '~' ? length - 1 : length + 1;
    }
}

void edit_buffer(CHAR_DATA *ch, const std::string& argument_in)
{
    DESCRIPTOR_DATA *d;
    EDITOR_DATA *edit;
    std::string argument = argument_in;
    std::string cmd;
    sh_int x, line, max_buf_lines;
    bool save;

    if ((d = ch->desc) == NULL)
    {
        send_to_char("You have no descriptor.\n", ch);
        return;
    }

    if (d->connected != CON_EDITING)
    {
        send_to_char("You can't do that!\n", ch);
        bug("Edit_buffer: d->connected != CON_EDITING");
        return;
    }

    if (ch->substate <= SUB_PAUSE)
    {
        send_to_char("You can't do that!\n", ch);
        bug("Edit_buffer: illegal ch->substate (%d)", ch->substate);
        d->connected = CON_PLAYING;
        return;
    }

    if (!ch->editor)
    {
        send_to_char("You can't do that!\n", ch);
        bug("Edit_buffer: null editor");
        d->connected = CON_PLAYING;
        return;
    }

    edit = ch->editor;
    save = FALSE;
    max_buf_lines = 24;

    if (ch->substate == SUB_MPROG_EDIT || ch->substate == SUB_HELP_EDIT)
        max_buf_lines = 48;

    if (!argument.empty() && (argument[0] == '/' || argument[0] == '\\'))
    {
        argument = one_argument(argument, cmd);

        if (cmd.size() > 1 && !str_cmp(cmd.c_str() + 1, "?"))
        {
            send_to_char("Editing commands\n---------------------------------\n", ch);
            send_to_char("/l              list buffer\n", ch);
            send_to_char("/c              clear buffer\n", ch);
            send_to_char("/d [line]       delete line\n", ch);
            send_to_char("/g <line>       goto line\n", ch);
            send_to_char("/i <line>       insert line\n", ch);
            send_to_char("/r <old> <new>  global replace\n", ch);
            send_to_char("/a              abort editing\n", ch);
            send_to_char("/f              format text ( to fit screen )\n", ch);
            if (get_trust(ch) > LEVEL_IMMORTAL)
                send_to_char("/! <command>    execute command (do not use another editing command)\n", ch);
            send_to_char("/s              save buffer\n\n> ", ch);
            return;
        }

        if (cmd.size() > 1 && !str_cmp(cmd.c_str() + 1, "c"))
        {
            memset(edit, '\0', sizeof(EDITOR_DATA));
            edit->numlines = 0;
            edit->on_line = 0;
            send_to_char("Buffer cleared.\n> ", ch);
            return;
        }

        if (cmd.size() > 1 && !str_cmp(cmd.c_str() + 1, "r"))
        {
            std::string rest = argument;
			std::string word1 = parse_quoted_token(rest);
			std::string word2 = parse_quoted_token(rest);
            int count = 0;

            if (word1.empty() || word2.empty())
            {
                send_to_char("Need word to replace, and replacement.\n> ", ch);
                return;
            }

            if (word1 == word2)
            {
                send_to_char("Done.\n> ", ch);
                return;
            }

            ch_printf(ch, "Replacing all occurrences of %s with %s...\n",
                      word1.c_str(), word2.c_str());


            for (x = 0; x < edit->numlines; x++)
            {
                std::string linebuf = editor_line_to_string(edit->line[x]);

				std::string::size_type pos = 0;

                while ((pos = linebuf.find(word1, pos)) != std::string::npos)
                {
                    ++count;
                    linebuf.replace(pos, word1.size(), word2);
                    pos += word2.size();
                }

                if (linebuf.size() > MAX_EDITOR_LINE_LEN - 2)
                    linebuf.resize(MAX_EDITOR_LINE_LEN - 2);



                editor_store_line(edit->line[x], linebuf);
            }

            update_editor_size(edit);
            ch_printf(ch, "Found and replaced %d occurrence(s).\n> ", count);
            return;
        }

		

        if (cmd.size() > 1 && !str_cmp(cmd.c_str() + 1, "f"))
        {
            const int wrap_width = 75;
            std::string new_lines[MAX_BUFFER_LINES];
            bool buffer_full = false;
            int new_numlines = 0;
            int old_numlines = edit->numlines;

            auto store_raw_line = [&](const std::string& text_in)
            {
                std::string text = text_in;

                if (new_numlines >= max_buf_lines)
                {
                    buffer_full = true;
                    return;
                }

                while (!text.empty() &&
                       (text.back() == '\r' || text.back() == '\n'))
                {
                    text.pop_back();
                }

                if (text.size() > MAX_EDITOR_LINE_LEN - 2)
                    text.resize(MAX_EDITOR_LINE_LEN - 2);

                new_lines[new_numlines++] = text;
            };

            auto is_blank_line = [](const std::string& s) -> bool
            {
                for (char c : s)
                {
                    if (c != ' ' && c != '\t' && c != '\r' && c != '\n')
                        return false;
                }
                return true;
            };

            auto ends_with_colon = [](const std::string& s) -> bool
            {
                size_t len = s.size();
                while (len > 0 &&
                       (s[len - 1] == ' ' || s[len - 1] == '\t' ||
                        s[len - 1] == '\r' || s[len - 1] == '\n'))
                {
                    --len;
                }

                return (len > 0 && s[len - 1] == ':');
            };

            auto is_indented_line = [](const std::string& s) -> bool
            {
                return (!s.empty() && (s[0] == ' ' || s[0] == '\t'));
            };

            auto is_bullet_or_special_line = [](const std::string& s) -> bool
            {
                if (s.empty())
                    return false;

                if (s[0] == '-' || s[0] == '*' || s[0] == '>')
                    return true;

                if (isdigit(static_cast<unsigned char>(s[0])))
                {
                    size_t i = 0;
                    while (i < s.size() && isdigit(static_cast<unsigned char>(s[i])))
                        ++i;

                    if (i < s.size() && (s[i] == '.' || s[i] == ')' || s[i] == ':'))
                        return true;
                }

                return false;
            };

            auto wrap_and_store_line = [&](const std::string& text)
            {
                if (text.empty())
                {
                    store_raw_line("");
                    return;
                }

                size_t old_p = 0;
                size_t end_mark = text.size();

                while (old_p < end_mark)
                {
                    if (new_numlines >= max_buf_lines)
                    {
                        buffer_full = true;
                        return;
                    }

                    size_t p = old_p + wrap_width;
                    if (p > end_mark)
                        p = end_mark;

                    size_t break_p = p;

                    if (p < end_mark)
                    {
                        while (break_p > old_p &&
                               text[break_p] != ' ' &&
                               text[break_p] != '\0')
                        {
                            --break_p;
                        }

                        if (break_p == old_p)
                            break_p = p;
                    }

                    if (break_p > end_mark)
                        break_p = end_mark;

                    std::string wrapped = text.substr(old_p, break_p - old_p);

                    while (!wrapped.empty() && wrapped.back() == ' ')
                        wrapped.pop_back();

                    store_raw_line(wrapped);

                    old_p = break_p;
                    while (old_p < end_mark && text[old_p] == ' ')
                        ++old_p;
                }
            };

            for (x = 0; x < old_numlines && !buffer_full; x++)
            {
                std::string clean = editor_line_to_string(edit->line[x]);

                clean.erase(std::remove(clean.begin(), clean.end(), '\r'), clean.end());
                clean.erase(std::remove(clean.begin(), clean.end(), '\n'), clean.end());

                int visible_len = static_cast<int>(clean.size());

                if (is_blank_line(clean))
                {
                    store_raw_line("");
                    continue;
                }

                if (is_indented_line(clean) ||
                    ends_with_colon(clean) ||
                    is_bullet_or_special_line(clean) ||
                    visible_len < wrap_width)
                {
                    store_raw_line(clean);
                    continue;
                }

                wrap_and_store_line(clean);
            }

            edit->on_line = 0;
            edit->numlines = 0;

            for (x = 0; x < new_numlines; x++)
            {
                editor_store_line(edit->line[x], new_lines[x]);
                edit->on_line++;
                edit->numlines++;
            }

            update_editor_size(edit);
            if (buffer_full)
                send_to_char("Buffer full.\n", ch);

            send_to_char("OK.\n> ", ch);
            return;
        }

        if (cmd.size() > 1 && !str_cmp(cmd.c_str() + 1, "i"))
        {
            if (edit->numlines >= max_buf_lines || edit->numlines >= MAX_EDITOR_LINES - 1)
                send_to_char("Buffer is full.\n> ", ch);
            else
            {
				if (!argument.empty())
                    line = std::atoi(argument.c_str()) - 1;
                else
                    line = edit->on_line;

                if (argument.empty() && line < 0)
                    line = edit->on_line;

                if (line < 0 || line > edit->numlines)
                    send_to_char("Out of range.\n> ", ch);
                else
                {
                    ++edit->numlines;
                    for (x = edit->numlines - 1; x > line; x--)
                        memmove(edit->line[x], edit->line[x - 1], strlen(edit->line[x - 1]) + 1);

                    edit->line[line][0] = '\0';
                    update_editor_size(edit);
                    send_to_char("Line inserted.\n> ", ch);
                }
            }
            return;
        }

        if (cmd.size() > 1 && !str_cmp(cmd.c_str() + 1, "d"))
        {
            if (edit->numlines == 0)
                send_to_char("Buffer is empty.\n> ", ch);
            else
            {
				if (!argument.empty())
                    line = std::atoi(argument.c_str()) - 1;
                else
                    line = edit->on_line;

                if (argument.empty() && line < 0)
                    line = edit->on_line;

                if (line < 0 || line >= edit->numlines)
                    send_to_char("Out of range.\n> ", ch);
                else
                {
                    if (line == 0 && edit->numlines == 1)
                    {
                        memset(edit, '\0', sizeof(EDITOR_DATA));
                        edit->numlines = 0;
                        edit->on_line = 0;
                        send_to_char("Line deleted.\n> ", ch);
                        return;
                    }

                    for (x = line; x < (edit->numlines - 1); x++)
                        memmove(edit->line[x], edit->line[x + 1],
                                strlen(edit->line[x + 1]) + 1);

                    edit->numlines--;
                    edit->line[edit->numlines][0] = '\0';

                    if (edit->on_line > edit->numlines)
                        edit->on_line = edit->numlines;

                    update_editor_size(edit);
                    send_to_char("Line deleted.\n> ", ch);
                }
            }
            return;
        }

        if (cmd.size() > 1 && !str_cmp(cmd.c_str() + 1, "g"))
        {
            if (edit->numlines == 0)
                send_to_char("Buffer is empty.\n> ", ch);
            else
            {
				if (!argument.empty())
					line = std::atoi(argument.c_str()) - 1;
				else
				{
					send_to_char("Goto what line?\n> ", ch);
					return;
				}

                if (line < 0)
                    line = edit->on_line;

                if (line < 0 || line > edit->numlines)
                    send_to_char("Out of range.\n> ", ch);
                else
                {
                    edit->on_line = line;
                    ch_printf(ch, "(On line %d)\n> ", line + 1);
                }
            }
            return;
        }

        if (cmd.size() > 1 && !str_cmp(cmd.c_str() + 1, "l"))
        {
            if (edit->numlines == 0)
                send_to_char("Buffer is empty.\n> ", ch);
            else
            {
                send_to_char("------------------\n", ch);
                for (x = 0; x < edit->numlines; x++)
                {
                    const char *line = edit->line[x];
                    ch_printf(ch, "%2d> %s\n", x + 1, line);
                }
                send_to_char("------------------\n> ", ch);
            }
            return;
        }

        if (cmd.size() > 1 && !str_cmp(cmd.c_str() + 1, "a"))
        {
            send_to_char("\nAborting... ", ch);
            stop_editing(ch);
            return;
        }

        if (get_trust(ch) > LEVEL_IMMORTAL &&
            cmd.size() > 1 && !str_cmp(cmd.c_str() + 1, "!"))
        {
            DO_FUN *last_cmd = ch->last_cmd;
            int substate = ch->substate;
            void *orig_dest_buf = ch->dest_buf;
            EDITOR_DATA *orig_editor = ch->editor;
            uint64_t orig_editor_id = get_editor_id(orig_editor);

            ch->substate = SUB_RESTRICTED;
            interpret(ch, !argument.empty() ? argument : std::string());

            bool ch_alive = false;
            for (CHAR_DATA *wch = first_char; wch; wch = wch->next)
            {
                if (wch == ch)
                {
                    ch_alive = true;
                    break;
                }
            }
            if (!ch_alive)
                return;

            if (ch->editor != nullptr && ch->editor == orig_editor &&
                orig_editor_id != 0 && get_editor_id(ch->editor) == orig_editor_id &&
                ch->substate == SUB_RESTRICTED &&
                ch->desc != nullptr && ch->desc->connected == CON_EDITING &&
                (orig_dest_buf == nullptr || ch->dest_buf == orig_dest_buf))
            {
                ch->substate = substate;
                ch->last_cmd = last_cmd;
                set_char_color(AT_GREEN, ch);
                send_to_char("\n> ", ch);
            }
            else if (ch->editor != nullptr &&
                     (ch->editor != orig_editor || get_editor_id(ch->editor) != orig_editor_id) &&
                     ch->substate > SUB_PAUSE && ch->substate != SUB_RESTRICTED &&
                     ch->desc != nullptr && ch->desc->connected == CON_EDITING)
            {
                /* A new editor session was opened; do not overwrite it with stale state. */
            }
            else
            {
                if (ch->editor != nullptr)
                    stop_editing(ch);
                ch->substate = SUB_NONE;
                ch->dest_buf = nullptr;
                ch->spare_ptr = nullptr;
                ch->last_cmd = nullptr;
            }
            return;
        }

        if (cmd.size() > 1 && !str_cmp(cmd.c_str() + 1, "s"))
        {
            d->connected = CON_PLAYING;
            if (!ch->last_cmd)
                return;
            char empty[] = "";
            (*ch->last_cmd)(ch, empty);
            return;
        }
    }

    update_editor_size(edit);
    if (edit->size + argument.size() + 1 >= MAX_STRING_LENGTH - 1)
    {
        send_to_char("You buffer is full.\n", ch);
    }
    else
    {
        std::string clean;
        int insert_at;
        int lines_needed = 0;

        clean.reserve(argument.size());

        for (size_t i = 0; i < argument.size(); ++i)
        {
            unsigned char c = static_cast<unsigned char>(argument[i]);

            if (c == '\r' || c == '\n' || c == '\t')
                c = ' ';

            clean.push_back(static_cast<char>(c));
        }

        while (!clean.empty() && clean.back() == ' ')
            clean.pop_back();

        insert_at = edit->on_line;
        if (insert_at < 0)
            insert_at = 0;
        if (insert_at > edit->numlines)
            insert_at = edit->numlines;

        if (clean.empty())
        {
            lines_needed = 1;
        }
        else
        {
            size_t pos = 0;
            while (pos < clean.size())
            {
                if ((clean.size() - pos) <= 75)
                {
                    lines_needed++;
                    break;
                }

                size_t breakp = pos + 75;
                while (breakp > pos && clean[breakp] != ' ')
                    --breakp;

                if (breakp == pos)
                    breakp = pos + 75;

                lines_needed++;
                pos = breakp;
                while (pos < clean.size() && clean[pos] == ' ')
                    ++pos;
            }
        }

        bool wrap_overflow = false;
        if (lines_needed > 1)
        {
            int shift = (insert_at < edit->numlines) ? (lines_needed - 1) : lines_needed;
            int available = max_buf_lines - edit->numlines;
            if (available < 0)
                available = 0;

            if (available < shift)
            {
                send_to_char("Buffer full.\n", ch);
                save = TRUE;
                wrap_overflow = true;
            }
            else if (insert_at < edit->numlines && shift > 0)
            {
                for (x = edit->numlines - 1; x > insert_at; x--)
                {
                    if (x + shift >= max_buf_lines)
                        continue;

                    memmove(edit->line[x + shift],
                            edit->line[x],
                            strlen(edit->line[x]) + 1);
                }

                edit->numlines += shift;
                if (edit->numlines > max_buf_lines)
                    edit->numlines = max_buf_lines;
            }
        }

        if (!wrap_overflow)
        {
            if (clean.empty())
            {
                if (insert_at >= max_buf_lines)
                {
                    send_to_char("Buffer full.\n", ch);
                    save = TRUE;
                }
                else
                {
                    edit->line[insert_at][0] = '\0';
                    insert_at++;
                }
            }
            else
            {
                size_t pos = 0;
                bool hit_full = false;

                if (insert_at >= max_buf_lines)
                    hit_full = true;

                while (pos < clean.size() && insert_at < max_buf_lines)
                {
                    if ((clean.size() - pos) <= 75)
                    {
                        std::string tail = clean.substr(pos);
                        if (tail.size() > MAX_EDITOR_LINE_LEN - 1)
                            tail.resize(MAX_EDITOR_LINE_LEN - 1);

                        editor_store_line(edit->line[insert_at], tail);
                        insert_at++;
                        pos = clean.size();
                        break;
                    }
                    else
                    {
                        size_t breakp = pos + 75;

                        while (breakp > pos && clean[breakp] != ' ')
                            --breakp;

                        if (breakp == pos)
                            breakp = pos + 75;

                        std::string out = clean.substr(pos, breakp - pos);

                        while (!out.empty() && out.back() == ' ')
                            out.pop_back();

                        editor_store_line(edit->line[insert_at], out);
                        insert_at++;

                        pos = breakp;
                        while (pos < clean.size() && clean[pos] == ' ')
                            ++pos;
                    }
                }

                if (pos < clean.size())
                    hit_full = true;

                if (hit_full)
                {
                    send_to_char("Buffer full.\n", ch);
                    save = TRUE;
                }
            }

            edit->on_line = insert_at;

            if (edit->on_line > edit->numlines)
                edit->numlines = edit->on_line;

            if (edit->numlines > max_buf_lines)
            {
                edit->numlines = max_buf_lines;
                send_to_char("Buffer full.\n", ch);
                save = TRUE;
            }
        }
    }

    update_editor_size(edit);
    if (save)
    {
        d->connected = CON_PLAYING;
        if (!ch->last_cmd)
            return;
        char empty[] = "";
        (*ch->last_cmd)(ch, empty);
        return;
    }

    send_to_char("> ", ch);
}
/*
void edit_buffer(CHAR_DATA *ch, char *argument)
{
    edit_buffer(ch, argument ? std::string(argument) : std::string());
}
*/
void free_reset( AREA_DATA *are, RESET_DATA *res )
{
    UNLINK( res, are->first_reset, are->last_reset, next, prev );
    DISPOSE( res );
}

void free_area( AREA_DATA *are )
{
    STR_DISPOSE( are->name );
    STR_DISPOSE( are->filename );
    while ( are->first_reset )
	free_reset( are, are->first_reset );
    DISPOSE( are );
    are = NULL;
}

void assign_area( CHAR_DATA *ch )
{
	std::string taf;
	AREA_DATA *tarea, *tmp;
	bool created = FALSE;

	if ( IS_NPC( ch ) )
	  return;
	if ( get_trust( ch ) >= LEVEL_AVATAR
	&&   ch->pcdata->r_range_lo
	&&   ch->pcdata->r_range_hi )
	{
	  tarea = ch->pcdata->area;
	  taf = str_printf("%s.are", capitalize( ch->name ).c_str() );
	  if ( !tarea )
	  {
		for ( tmp = first_build; tmp; tmp = tmp->next )
			if ( !str_cmp( taf, tmp->filename ) )
			{  
			  tarea = tmp;
			  break;
			}
	  }
	  if ( !tarea )
	  {
	    log_printf_plus( LOG_NORMAL, ch->top_level, "Creating area entry for %s", ch->name );
//	    log_string_plus( buf, LOG_NORMAL, ch->top_level );
	    CREATE( tarea, AREA_DATA, 1 );
		tarea->game = ch->game;
	    LINK( tarea, first_build, last_build, next, prev );
	    tarea->first_reset	= NULL;
	    tarea->last_reset	= NULL;
	    tarea->name		= str_dup( str_printf( "{W%s{w's area in progress", ch->name ) );
	    tarea->filename	= str_dup( taf );
	    tarea->author 	= STRALLOC( std::string(ch->name) );
	    tarea->age		= 0;
	    tarea->nplayer	= 0;
	         SET_BIT( tarea->flags, AFLAG_NOQUEST );

	    created = TRUE;
	  }
	  else
	  {
	    log_printf_plus( LOG_NORMAL, ch->top_level, "Updating area entry for %s", ch->name );
//	    log_string_plus( buf, LOG_NORMAL, ch->top_level );
	  }
	  tarea->low_r_vnum	= ch->pcdata->r_range_lo;
	  tarea->low_o_vnum	= ch->pcdata->o_range_lo;
	  tarea->low_m_vnum	= ch->pcdata->m_range_lo;
	  tarea->hi_r_vnum	= ch->pcdata->r_range_hi;
	  tarea->hi_o_vnum	= ch->pcdata->o_range_hi;
	  tarea->hi_m_vnum	= ch->pcdata->m_range_hi;
	  ch->pcdata->area	= tarea;
	  if ( created )
	  	sort_area( tarea, TRUE );
	}
}

void do_aassign( CHAR_DATA *ch, char *argument )
{
	std::string buf;
	AREA_DATA *tarea, *tmp;

	if ( IS_NPC( ch ) )
	  return;

	if ( argument[0] == '\0' )
	{
	    send_to_char( "Syntax: aassign <filename.are>\n", ch );
	    return;
	}

	if ( !str_cmp( "none", argument )
	||   !str_cmp( "null", argument )
	||   !str_cmp( "clear", argument ) )
	{
	    ch->pcdata->area = NULL;
	    assign_area( ch );
	    if ( !ch->pcdata->area )
	      send_to_char( "Area pointer cleared.\n", ch );
	    else
	      send_to_char( "Originally assigned area restored.\n", ch );
	    return;
	} 

	buf = argument;
        tarea = NULL;

/*	if ( get_trust(ch) >= ch->game->get_sysdata()->level_modify_proto )   */

	if ( get_trust(ch) >= LEVEL_GREATER
        ||  (is_name( buf, ch->pcdata->bestowments )
        &&   get_trust(ch) >= ch->game->get_sysdata()->level_modify_proto) )
	  for ( tmp = first_area; tmp; tmp = tmp->next )
	    if ( !str_cmp( buf, tmp->filename ) )
	    {  
		tarea = tmp;
		break;
	    }

	if ( !tarea )
	  for ( tmp = first_build; tmp; tmp = tmp->next )
	    if ( !str_cmp( buf, tmp->filename ) )
	    {
/*		if ( get_trust(ch) >= sysdata.level_modify_proto  */
		if ( get_trust(ch) >= LEVEL_GREATER
	        ||   is_name( tmp->filename, ch->pcdata->bestowments ) )
		{  
		    tarea = tmp;
		    break;
		}
		else
		{
		    send_to_char( "You do not have permission to use that area.\n", ch );
		    return;
		}
	    }
	 
	if ( !tarea )
	{
	    if ( get_trust(ch) >= ch->game->get_sysdata()->level_modify_proto )
		send_to_char( "No such area.  Use 'zones'.\n", ch );
	    else
		send_to_char( "No such area.  Use 'newzones'.\n", ch );
	    return;
	}
	ch->pcdata->area = tarea;
	ch_printf( ch, "Assigning you: %s\n", tarea->name );
	return;
}


EXTRA_DESCR_DATA *SetRExtra( ROOM_INDEX_DATA *room, const std::string& keywords )
{
    EXTRA_DESCR_DATA *ed;
    
    for ( ed = room->first_extradesc; ed; ed = ed->next )
    {
	  if ( is_name( keywords, ed->keyword ) )
	    break;
    }
    if ( !ed )
    {
	CREATE( ed, EXTRA_DESCR_DATA, 1 );
	LINK( ed, room->first_extradesc, room->last_extradesc, next, prev );
	ed->keyword	= STRALLOC( keywords );
	ed->description	= STRALLOC( "" );
	top_ed++;
    }
    return ed;
}

bool DelRExtra( ROOM_INDEX_DATA *room, const std::string& keywords )
{
    EXTRA_DESCR_DATA *rmed;
    
    for ( rmed = room->first_extradesc; rmed; rmed = rmed->next )
    {
	  if ( is_name( keywords, rmed->keyword ) )
	    break;
    }
    if ( !rmed )
      return FALSE;
    olc_invalidate_target( rmed, "Your room extra description was removed; editing aborted.\n" );
    for ( CHAR_DATA *ech = first_char; ech; ech = ech->next )
    {
        if ( ech->dest_buf == rmed &&
             ( ech->substate == SUB_ROOM_EXTRA ||
               ( ech->substate == SUB_RESTRICTED && ech->desc && ech->desc->connected == CON_EDITING ) ) )
        {
            stop_editing( ech );
            ech->substate = SUB_NONE;
            ech->dest_buf = NULL;
            ech->spare_ptr = NULL;
            ech->last_cmd = NULL;
            if ( ech->desc && ech->desc->connected == CON_EDITING )
                ech->desc->connected = CON_PLAYING;
            send_to_char( "Your room extra description was removed; editing aborted.\n", ech );
        }
    }
    UNLINK( rmed, room->first_extradesc, room->last_extradesc, next, prev );
    STRFREE( rmed->keyword );
    STRFREE( rmed->description );
    DISPOSE( rmed );
    top_ed--;
    return TRUE;
}

EXTRA_DESCR_DATA *SetOExtra( OBJ_DATA *obj, const std::string& keywords )
{
    EXTRA_DESCR_DATA *ed;
    
    for ( ed = obj->first_extradesc; ed; ed = ed->next )
    {
	  if ( is_name( keywords, ed->keyword ) )
	    break;
    }
    if ( !ed )
    {
	CREATE( ed, EXTRA_DESCR_DATA, 1 );
	LINK( ed, obj->first_extradesc, obj->last_extradesc, next, prev );
	ed->keyword	= STRALLOC( keywords );
	ed->description	= STRALLOC( "" );
	top_ed++;
    }
    return ed;
}

bool DelOExtra( OBJ_DATA *obj, const std::string& keywords )
{
    EXTRA_DESCR_DATA *rmed;
    
    for ( rmed = obj->first_extradesc; rmed; rmed = rmed->next )
    {
	  if ( is_name( keywords, rmed->keyword ) )
	    break;
    }
    if ( !rmed )
      return FALSE;
    olc_invalidate_target( rmed, "Your object extra description was removed; editing aborted.\n" );
    for ( CHAR_DATA *ech = first_char; ech; ech = ech->next )
    {
        if ( ech->dest_buf == rmed &&
             ( ech->substate == SUB_OBJ_EXTRA ||
               ( ech->substate == SUB_RESTRICTED && ech->desc && ech->desc->connected == CON_EDITING ) ) )
        {
            stop_editing( ech );
            ech->substate = SUB_NONE;
            ech->dest_buf = NULL;
            ech->spare_ptr = NULL;
            ech->last_cmd = NULL;
            if ( ech->desc && ech->desc->connected == CON_EDITING )
                ech->desc->connected = CON_PLAYING;
            send_to_char( "Your object extra description was removed; editing aborted.\n", ech );
        }
    }
    UNLINK( rmed, obj->first_extradesc, obj->last_extradesc, next, prev );
    STRFREE( rmed->keyword );
    STRFREE( rmed->description );
    DISPOSE( rmed );
    top_ed--;
    return TRUE;
}

EXTRA_DESCR_DATA *SetOExtraProto( OBJ_INDEX_DATA *obj, const std::string& keywords )
{
    EXTRA_DESCR_DATA *ed;
    
    for ( ed = obj->first_extradesc; ed; ed = ed->next )
    {
	  if ( is_name( keywords, ed->keyword ) )
	    break;
    }
    if ( !ed )
    {
	CREATE( ed, EXTRA_DESCR_DATA, 1 );
	LINK( ed, obj->first_extradesc, obj->last_extradesc, next, prev );
	ed->keyword	= STRALLOC( keywords );
	ed->description	= STRALLOC( "" );
	top_ed++;
    }
    return ed;
}

bool DelOExtraProto( OBJ_INDEX_DATA *obj, const std::string& keywords )
{
    EXTRA_DESCR_DATA *rmed;
    
    for ( rmed = obj->first_extradesc; rmed; rmed = rmed->next )
    {
	  if ( is_name( keywords, rmed->keyword ) )
	    break;
    }
    if ( !rmed )
      return FALSE;
    olc_invalidate_target( rmed, "Your object extra description was removed; editing aborted.\n" );
    for ( CHAR_DATA *ech = first_char; ech; ech = ech->next )
    {
        if ( ech->dest_buf == rmed &&
             ( ech->substate == SUB_OBJ_EXTRA ||
               ( ech->substate == SUB_RESTRICTED && ech->desc && ech->desc->connected == CON_EDITING ) ) )
        {
            stop_editing( ech );
            ech->substate = SUB_NONE;
            ech->dest_buf = NULL;
            ech->spare_ptr = NULL;
            ech->last_cmd = NULL;
            if ( ech->desc && ech->desc->connected == CON_EDITING )
                ech->desc->connected = CON_PLAYING;
            send_to_char( "Your object extra description was removed; editing aborted.\n", ech );
        }
    }
    UNLINK( rmed, obj->first_extradesc, obj->last_extradesc, next, prev );
    STRFREE( rmed->keyword );
    STRFREE( rmed->description );
    DISPOSE( rmed );
    top_ed--;
    return TRUE;
}

static bool publish_area_file( const std::string &filename, const std::string &temporary )
{
    namespace fs = std::filesystem;
    const std::string backup = filename + ".bak";
    const std::string backup_temp = backup + ".tmp";
    std::error_code error;

    if ( fs::exists( filename, error ) )
    {
        fs::copy_file( filename, backup_temp, fs::copy_options::overwrite_existing, error );
        if ( !error )
            fs::rename( backup_temp, backup, error );
    }
    if ( !error )
        fs::rename( temporary, filename, error );

    if ( error )
    {
        bug( "fold_area: cannot publish %s: %s", filename.c_str(), error.message().c_str() );
        std::error_code cleanup_error;
        fs::remove( backup_temp, cleanup_error );
        return false;
    }

    const fs::path parent = fs::path( filename ).parent_path();
    const int directory = open( parent.empty() ? "." : parent.c_str(), O_RDONLY | O_DIRECTORY );
    if ( directory < 0 )
        bug( "fold_area: cannot open parent directory for %s: %s", filename.c_str(), strerror(errno) );
    else
    {
        if ( fsync( directory ) != 0 )
            bug( "fold_area: cannot sync published area %s: %s", filename.c_str(), strerror(errno) );
        close( directory );
    }
    // A published file must remain the in-memory state even if directory sync reports an error.
    return true;
}

static bool fold_area_file( AREA_DATA *tarea, const std::string& filename, bool install )
{
    RESET_DATA		*treset;
    ROOM_INDEX_DATA	*room;
    MOB_INDEX_DATA	*pMobIndex;
    OBJ_INDEX_DATA	*pObjIndex;
    MPROG_DATA		*mprog;
    EXIT_DATA		*xit;
    EXTRA_DESCR_DATA	*ed;
    AFFECT_DATA		*paf;
    SHOP_DATA		*pShop;
//    char		 buf[MAX_STRING_LENGTH];
    FILE		*fpout;
    int			 vnum;
    int			 val0, val1, val2, val3, val4, val5;
    bool		 complexmob;

    if ( !str_cmp( tarea->filename, "help.are" ) )
        return false;  /* The help index uses the hset writer. */

    log_printf_plus( LOG_ALL, LEVEL_GREATER, "Saving %s...", tarea->filename );

    const std::string buf = filename + ".tmp";
    FCLOSE( fpReserve );
    if ( ( fpout = fopen( buf.c_str(), "w" ) ) == NULL )
    {
	bug( "fold_area: fopen" );
	perror( buf.c_str() );
	fpReserve = fopen( NULL_FILE, "r" );
	return false;
    }
    
    fprintf( fpout, "#AREA   %s~\n\n\n\n", tarea->name );

    fprintf( fpout, "#AUTHOR %s~\n\n", tarea->author );
    fprintf( fpout, "#RANGES\n");
    fprintf( fpout, "%d %d %d %d\n", tarea->low_soft_range,
				     tarea->hi_soft_range,
		 		     tarea->low_hard_range,
			   	     tarea->hi_hard_range );
    fprintf( fpout, "$\n\n");
    if ( tarea->resetmsg )	/* Rennard */
	fprintf( fpout, "#RESETMSG %s~\n\n", tarea->resetmsg );
    if ( tarea->reset_frequency )
	fprintf( fpout, "#FLAGS\n%d %d\n\n",
		tarea->flags, tarea->reset_frequency );
    else
	fprintf( fpout, "#FLAGS\n%d\n\n", tarea->flags );

    fprintf( fpout, "#ECONOMY %d %d\n\n", tarea->high_economy, tarea->low_economy );

    /* save mobiles */
    fprintf( fpout, "#MOBILES\n" );
    for ( vnum = tarea->low_m_vnum; vnum <= tarea->hi_m_vnum; vnum++ )
    {
	if ( (pMobIndex = get_mob_index( vnum )) == NULL )
	  continue;
	if ( pMobIndex->perm_str != 13	||   pMobIndex->perm_int   != 13
	||   pMobIndex->perm_wis != 13	||   pMobIndex->perm_dex   != 13
	||   pMobIndex->perm_con != 13	||   pMobIndex->perm_cha   != 13
	||   pMobIndex->perm_lck != 13
	||   pMobIndex->hitroll  != 0	||   pMobIndex->damroll    != 0
	||   pMobIndex->race	 != 0
	||   pMobIndex->attacks	 != 0	||   pMobIndex->defenses   != 0
	||   pMobIndex->height	 != 0	||   pMobIndex->weight	   != 0
	||   pMobIndex->speaks.any()	||   pMobIndex->speaking   != 0
	||   pMobIndex->xflags	 != 0   ||   pMobIndex->numattacks != 1
	||   pMobIndex->vip_flags.any() )
	  complexmob = TRUE;
	else
	  complexmob = FALSE;
	fprintf( fpout, "#%d\n",	vnum				);
	fprintf( fpout, "%s~\n",	pMobIndex->player_name		);
	fprintf( fpout,	"%s~\n",	pMobIndex->short_descr		);
	fprintf( fpout,	"%s~\n",	strip_cr(pMobIndex->long_descr)	);
	fprintf( fpout, "%s~\n",	strip_cr(pMobIndex->description));
	fprintf( fpout, "%d %d %d %c\n",
					-9999,
					-9999,
					pMobIndex->alignment,
					complexmob ? 'Z' : 'S'		);
		/* C changed to Z for swreality vip_flags  */
	FLAG_SET act_flags = pMobIndex->act;
	if ( install )
	  BV_REMOVE_BIT( act_flags, ACT_PROTOTYPE );
	fwrite_bitset(fpout,NULL, act_flags);
	fwrite_bitset(fpout,NULL, pMobIndex->affected_by);	
	fprintf( fpout, "%d %d %d ",	pMobIndex->level,
					0,
					pMobIndex->ac			);
	fprintf( fpout, "%dd%d+%d ",	pMobIndex->hitnodice,
					pMobIndex->hitsizedice,
					pMobIndex->hitplus		);
	fprintf( fpout, "%dd%d+%d\n",	pMobIndex->damnodice,
					pMobIndex->damsizedice,
					pMobIndex->damplus		);
	fprintf( fpout, "%d 0\n",	pMobIndex->gold			);
	fprintf( fpout, "%d %d %d\n",	pMobIndex->position,
					pMobIndex->defposition,
					pMobIndex->sex			);
	if ( complexmob )
	{
	  fprintf( fpout, "%d %d %d %d %d %d %d\n",
					pMobIndex->perm_str,
					pMobIndex->perm_int,
					pMobIndex->perm_wis,
					pMobIndex->perm_dex,
					pMobIndex->perm_con,
					pMobIndex->perm_cha,
					pMobIndex->perm_lck );
	  fprintf( fpout, "%d %d %d %d %d\n",
					pMobIndex->saving_poison_death,
					pMobIndex->saving_wand,
					pMobIndex->saving_para_petri,
					pMobIndex->saving_breath,
					pMobIndex->saving_spell_staff );
	  fprintf( fpout, "%d 0 %d %d %d %d %d\n",
					pMobIndex->race,
					pMobIndex->height,
					pMobIndex->weight,
					-9999,
					pMobIndex->speaking,
					pMobIndex->numattacks );
	  fwrite_bitset(fpout, NULL, pMobIndex->speaks);

	  fprintf( fpout, "%d %d %d %d %d %d %d %d\n",
					pMobIndex->hitroll,
					pMobIndex->damroll,
					pMobIndex->xflags,
					-9999,
					-9999,
					-9999,
					pMobIndex->attacks,
					pMobIndex->defenses );
	  fwrite_bitset(fpout, NULL, pMobIndex->vip_flags);
	  fwrite_bitset(fpout, NULL, pMobIndex->resistant);
	  fwrite_bitset(fpout, NULL, pMobIndex->immune);
	  fwrite_bitset(fpout, NULL, pMobIndex->susceptible);

//	fprintf( fpout, "%d 0 0 0 0 0 0 0\n",
//	                pMobIndex->vip_flags );
	}
	if ( pMobIndex->mudprogs )
	{
	  for ( mprog = pMobIndex->mudprogs; mprog; mprog = mprog->next )
		fprintf( fpout, "> %s %s~\n%s~\n",
				mprog_type_to_name( mprog->type ),
				mprog->arglist, strip_cr(mprog->comlist) );
	  fprintf( fpout, "|\n" );	  
	}
    }
    fprintf( fpout, "#0\n\n\n" );

    /* save objects */
    fprintf( fpout, "#OBJECTS\n" );
    for ( vnum = tarea->low_o_vnum; vnum <= tarea->hi_o_vnum; vnum++ )
    {
	if ( (pObjIndex = get_obj_index( vnum )) == NULL )
	  continue;
	fprintf( fpout, "#%d\n",	vnum				);
	fprintf( fpout, "%s~\n",	pObjIndex->name			);
	fprintf( fpout, "%s~\n",	pObjIndex->short_descr		);
	fprintf( fpout, "%s~\n",	pObjIndex->description		);
	fprintf( fpout, "%s~\n",	pObjIndex->action_desc		);
	if ( pObjIndex->layers )
	  fprintf( fpout, "%d %d %d %d\n",	pObjIndex->item_type,
						-9999, // Sentinel - new BitSet extra_flags file format will have this number always be -9999
						-9999, // Sentinel - new BitSet wear_flags file format will have this number always be -9999
						pObjIndex->layers	); 
	else
	  fprintf( fpout, "%d %d %d\n",	pObjIndex->item_type,
					-9999,
					-9999	); 
 	fwrite_bitset(fpout, NULL, pObjIndex->wear_flags);
	FLAG_SET object_flags = pObjIndex->objflags;
	if ( install )
	  BV_REMOVE_BIT( object_flags, ITEM_PROTOTYPE );
	fwrite_bitset(fpout, NULL, object_flags);
	
	val0 = pObjIndex->value[0];
	val1 = pObjIndex->value[1];
	val2 = pObjIndex->value[2];
	val3 = pObjIndex->value[3];
	val4 = pObjIndex->value[4];
	val5 = pObjIndex->value[5];
	switch ( pObjIndex->item_type )
	{
	case ITEM_PILL:
	case ITEM_POTION:
	case ITEM_SCROLL:
	    if ( IS_VALID_SN(val1) ) val1 = skill_table[val1]->slot;
	    if ( IS_VALID_SN(val2) ) val2 = skill_table[val2]->slot;
	    if ( IS_VALID_SN(val3) ) val3 = skill_table[val3]->slot;
	    break;
	case ITEM_DEVICE:
	    if ( IS_VALID_SN(val3) ) val3 = skill_table[val3]->slot;
	    break;
	case ITEM_SALVE:
	    if ( IS_VALID_SN(val4) ) val4 = skill_table[val4]->slot;
	    if ( IS_VALID_SN(val5) ) val5 = skill_table[val5]->slot;
	    break;
	}
	if ( val4 || val5 )
	  fprintf( fpout, "%d %d %d %d %d %d\n",val0, 
						val1,
						val2,
						val3,
						val4,
						val5 );
	else
	  fprintf( fpout, "%d %d %d %d\n",	val0, 
						val1,
						val2,
						val3 );

	fprintf( fpout, "%d %d %d\n",	pObjIndex->weight,
					pObjIndex->cost,
					(int) (pObjIndex->cost / 10)	);
	fprintf( fpout, "T ");
	fwrite_bitset(fpout, NULL, pObjIndex->trig_flags);

	for ( ed = pObjIndex->first_extradesc; ed; ed = ed->next )
	   fprintf( fpout, "E\n%s~\n%s~\n",
			ed->keyword, strip_cr( ed->description )	);

	for ( paf = pObjIndex->first_affect; paf; paf = paf->next )
	   fprintf( fpout, "A\n%d %d\n", paf->location,
	     ((paf->location == APPLY_WEAPONSPELL
	    || paf->location == APPLY_WEARSPELL
	    || paf->location == APPLY_REMOVESPELL
	    || paf->location == APPLY_STRIPSN)
	    && IS_VALID_SN(paf->modifier))
	    ? skill_table[paf->modifier]->slot : paf->modifier		);

	if ( pObjIndex->mudprogs )
	{
	  for ( mprog = pObjIndex->mudprogs; mprog; mprog = mprog->next )
		fprintf( fpout, "> %s %s~\n%s~\n",
				mprog_type_to_name( mprog->type ),
				mprog->arglist, strip_cr(mprog->comlist) );
	  fprintf( fpout, "|\n" );	  
	}
    }
    fprintf( fpout, "#0\n\n\n" );

    /* save rooms   */
    fprintf( fpout, "#ROOMS\n" );
    for ( vnum = tarea->low_r_vnum; vnum <= tarea->hi_r_vnum; vnum++ )
    {
	if ( (room = get_room_index( vnum )) == NULL )
	  continue;
	fprintf( fpout, "#%d\n",	vnum				);
	fprintf( fpout, "%s~\n",	room->name			);
	fprintf( fpout, "%s~\n",	strip_cr( room->description )	);
	if ( (room->tele_delay > 0 && room->tele_vnum > 0) || room->tunnel > 0 )
	  fprintf( fpout, "0 %d %d %d %d %d\n",	-9999,
						room->sector_type,
						room->tele_delay,
						room->tele_vnum,
						room->tunnel		);
	else
	  fprintf( fpout, "0 %d %d\n",	-9999,
					room->sector_type	);
	FLAG_SET room_flags = room->room_flags;
	if ( install )
	  BV_REMOVE_BIT( room_flags, ROOM_PROTOTYPE );
	fwrite_bitset(fpout, NULL, room_flags);
	if ( room->home_generation != 0 )
	  fprintf( fpout, "G %d\n", room->home_generation );
	for ( xit = room->first_exit; xit; xit = xit->next )
	{
	   if ( IS_SET(xit->exit_info, EX_PORTAL) ) /* don't fold portals */
		continue;
	   fprintf( fpout, "D%d\n",		xit->vdir );
	   fprintf( fpout, "%s~\n",		strip_cr( xit->description ) );
	   fprintf( fpout, "%s~\n",		strip_cr( xit->keyword ) );
	   if ( xit->distance > 1 )
	     fprintf( fpout, "%d %d %d %d\n",	xit->exit_info & ~EX_BASHED,
	   					xit->key,
	   					xit->vnum,
	   					xit->distance );
	   else
	     fprintf( fpout, "%d %d %d\n",	xit->exit_info & ~EX_BASHED,
	   					xit->key,
	   					xit->vnum );
	}	
	for ( ed = room->first_extradesc; ed; ed = ed->next )
	   fprintf( fpout, "E\n%s~\n%s~\n",
			ed->keyword, strip_cr( ed->description ));

	if ( room->map )   /* maps */
	{
	   char entry_ch = room->map->entry ? room->map->entry : ' ';
	   fprintf( fpout, "M %d %d %d %c\n",	room->map->vnum
					      , room->map->x
					      , room->map->y
					      , entry_ch );
	}
	if ( room->mudprogs )
	{
	  for ( mprog = room->mudprogs; mprog; mprog = mprog->next )
		fprintf( fpout, "> %s %s~\n%s~\n",
				mprog_type_to_name( mprog->type ),
				mprog->arglist, strip_cr(mprog->comlist) );
	  fprintf( fpout, "|\n" );	  
	}
	fprintf( fpout, "S\n" );
    }
    fprintf( fpout, "#0\n\n\n" );

    /* save resets   */
    fprintf( fpout, "#RESETS\n" );
    for ( treset = tarea->first_reset; treset; treset = treset->next )
    {
	switch( treset->command ) /* extra arg1 arg2 arg3 */
	{
	  default:  case '*': break;
	  case 'm': case 'M':
	  case 'o': case 'O':
	  case 'p': case 'P':
	  case 'e': case 'E':
	  case 'd': case 'D':
	  case 't': case 'T':
		fprintf( fpout, "%c %d %d %d %d\n", UPPER(treset->command),
		treset->extra, treset->arg1, treset->arg2, treset->arg3 );
		break;
	  case 'g': case 'G':
	  case 'r': case 'R':
		fprintf( fpout, "%c %d %d %d\n", UPPER(treset->command),
		treset->extra, treset->arg1, treset->arg2 );
		break;
	}
    }
    fprintf( fpout, "S\n\n\n" );

    /* save shops */
    fprintf( fpout, "#SHOPS\n" );
    for ( vnum = tarea->low_m_vnum; vnum <= tarea->hi_m_vnum; vnum++ )
    {
	if ( (pMobIndex = get_mob_index( vnum )) == NULL )
	  continue;
	if ( (pShop = pMobIndex->pShop) == NULL )
	  continue;
	fprintf( fpout, "%d   R ",
		 pShop->keeper);
		 fwrite_bitset_noCR(fpout, NULL, pShop->shop_type);
	fprintf( fpout, " ");
		 fwrite_bitset_noCR(fpout, NULL, pShop->buy_type);
	fprintf( fpout, "   %3d %3d %3d       %2d %2d",
		 pShop->profit_buy,
		 pShop->profit_sell,
		 pShop->profit_fix,
		 pShop->open_hour,
		 pShop->close_hour );
	if ( pShop->separate_repair )
	{
	    fprintf( fpout, " F %d %d ", pShop->repair_open_hour, pShop->repair_close_hour );
	    fwrite_bitset_noCR( fpout, NULL, pShop->repair_type );
	}
	fprintf( fpout, "    ; %s\n", pMobIndex->short_descr );
    }
    fprintf( fpout, "0\n\n\n" );

    /* save specials */
    fprintf( fpout, "#SPECIALS\n" );
    for ( vnum = tarea->low_m_vnum; vnum <= tarea->hi_m_vnum; vnum++ )
    {
	if ( (pMobIndex = get_mob_index( vnum )) == NULL )
	  continue;
	if ( pMobIndex->spec_fun )
	   fprintf( fpout, "M  %d %s\n",	pMobIndex->vnum,
					lookup_spec( pMobIndex->spec_fun ) );
        if ( pMobIndex->spec_2 )
	   fprintf( fpout, "M  %d %s\n",	pMobIndex->vnum,
					lookup_spec( pMobIndex->spec_2 ) );
    }
    fprintf( fpout, "S\n\n\n" );

    /* END */
    fprintf( fpout, "#$\n" );

    bool written = fflush( fpout ) == 0 && !ferror( fpout ) && fsync( fileno(fpout) ) == 0;
    if ( fclose( fpout ) != 0 )
        written = false;
    fpReserve = fopen( NULL_FILE, "r" );

    if ( !written )
        bug( "fold_area: could not finish writing %s", buf.c_str() );
    if ( !written || !publish_area_file( filename, buf ) )
    {
        std::error_code cleanup_error;
        std::filesystem::remove( buf, cleanup_error );
        return false;
    }

    if ( install )
    {
        for ( vnum = tarea->low_m_vnum; vnum <= tarea->hi_m_vnum; ++vnum )
            if ( (pMobIndex = get_mob_index( vnum )) != nullptr )
                BV_REMOVE_BIT( pMobIndex->act, ACT_PROTOTYPE );
        for ( vnum = tarea->low_o_vnum; vnum <= tarea->hi_o_vnum; ++vnum )
            if ( (pObjIndex = get_obj_index( vnum )) != nullptr )
                BV_REMOVE_BIT( pObjIndex->objflags, ITEM_PROTOTYPE );
        for ( vnum = tarea->low_r_vnum; vnum <= tarea->hi_r_vnum; ++vnum )
        {
            room = get_room_index( vnum );
            if ( !room )
                continue;

            BV_REMOVE_BIT( room->room_flags, ROOM_PROTOTYPE );
            for ( CHAR_DATA *victim = room->first_person, *next; victim; victim = next )
            {
                next = victim->next_in_room;
                if ( IS_NPC( victim ) && BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
                    extract_char( victim, TRUE );
            }
            for ( OBJ_DATA *obj = room->first_content, *next; obj; obj = next )
            {
                next = obj->next_content;
                if ( BV_IS_SET( obj->objflags, ITEM_PROTOTYPE ) )
                    extract_obj( obj );
            }
        }
    }
    return true;
}

bool fold_area( AREA_DATA *tarea, const std::string& filename, bool install )
{
    return fold_area_file( tarea, filename, install );
}

void do_savearea( CHAR_DATA *ch, char *argument )
{
    AREA_DATA	*tarea;
    std::string filename;

    if ( IS_NPC(ch) || get_trust( ch ) < LEVEL_AVATAR || !ch->pcdata
    ||  ( argument[0] == '\0' && !ch->pcdata->area) )
    {
	send_to_char( "You don't have an assigned area to save.\n", ch );
	return;
    }

    if ( argument[0] == '\0' )
	tarea = ch->pcdata->area;
    else
    {
	bool found;

	if ( get_trust( ch ) < LEVEL_GOD )
	{
	    send_to_char( "You can only save your own area.\n", ch );
	    return;
	}
	for ( found = FALSE, tarea = first_build; tarea; tarea = tarea->next )
	    if ( !str_cmp( tarea->filename, argument ) )
	    {
		found = TRUE;
		break;
	    }
	if ( !found )
	{
	    send_to_char( "Area not found.\n", ch );
	    return;
	}
    }

    if ( !tarea )
    {
	send_to_char( "No area to save.\n", ch );
	return;
    }

/* Ensure not wiping out their area with save before load - Scryn 8/11 */
    if ( !IS_SET(tarea->status, AREA_LOADED ) )
    {
	send_to_char( "Your area is not loaded!\n", ch );
	return;
    }

    filename = str_printf("%s%s", BUILD_DIR, tarea->filename);
    send_to_char( fold_area_file( tarea, filename, FALSE ) ? "Done.\n" : "Area save failed.\n", ch );
}

void do_loadarea( CHAR_DATA *ch, char *argument )
{
    AREA_DATA	*tarea;
    std::string filename;
    int		tmp;

    if ( IS_NPC(ch) || get_trust( ch ) < LEVEL_AVATAR || !ch->pcdata
    ||  ( argument[0] == '\0' && !ch->pcdata->area) )
    {
	send_to_char( "You don't have an assigned area to load.\n", ch );
	return;
    }

	if (!ch->game)
	{
		send_to_char( "You must be in a game to load an area.\n", ch );
		return;
	}

    if ( argument[0] == '\0' )
	tarea = ch->pcdata->area;
    else
    {
	bool found;

	for ( found = FALSE, tarea = first_build; tarea; tarea = tarea->next )
	    if ( !str_cmp( tarea->filename, argument ) )
	    {
		found = TRUE;
		break;
	    }
		if ( IS_NPC(ch) || ( get_trust(ch) < LEVEL_GOD
	        &&   tarea && !is_name( tarea->filename, ch->pcdata->bestowments ) ) )
	{
	    send_to_char( "You can only load areas you have permission for.\n", ch );
	    return;
	}
	if ( !found )
	{
	    send_to_char( "Area not found.\n", ch );
	    return;
	}
    }

    if ( !tarea )
    {
	send_to_char( "No area to load.\n", ch );
	return;
    }

/* Stops char from loading when already loaded - Scryn 8/11 */
    if ( IS_SET ( tarea->status, AREA_LOADED) )
    { 
	send_to_char( "Your area is already loaded.\n", ch );
	return;
    }
    filename = str_printf("%s%s", BUILD_DIR, tarea->filename);
    send_to_char( "Loading...\n", ch );
    load_area_file( ch->game, tarea, filename );
    send_to_char( "Linking exits...\n", ch );
    fix_area_exits( tarea );
    if ( tarea->first_reset )
    {
	tmp = tarea->nplayer;
	tarea->nplayer = 0;
	send_to_char( "Resetting area...\n", ch );
	reset_area( ch->game, tarea );
	tarea->nplayer = tmp;
    }
    send_to_char( "Done.\n", ch );
}

/*
 * Dangerous command.  Can be used to install an area that was either:
 *   (a) already installed but removed from area.lst
 *   (b) designed offline
 * The mud will likely crash if:
 *   (a) this area is already loaded
 *   (b) it contains vnums that exist
 *   (c) the area has errors
 *
 * NOTE: Use of this command is not recommended.		-Thoric
 */
void do_unfoldarea( CHAR_DATA *ch, char *argument )
{

    if ( !argument || argument[0] == '\0' )
    {
	send_to_char( "Unfold what?\n", ch );
	return;
    }

    fBootDb = TRUE;
    load_area_file( ch->game, last_area, argument );
    fBootDb = FALSE;
    return;
}


void do_foldarea( CHAR_DATA *ch, char *argument )
{
    AREA_DATA	*tarea;
    std::string arg;
	std::string argstr = argument;
       
    argstr = one_argument( argstr, arg );
    if ( arg.empty() )
    {
	send_to_char( "Usage: foldarea <filename> [remproto]\n", ch );
	return;
    }

    for ( tarea = first_area; tarea; tarea = tarea->next )
    {
	if ( !str_cmp( tarea->filename, arg ) )
	{
	  if ( !str_cmp( tarea->filename, "help.are" ) )
	  {
	    send_to_char( "Save the help index with hset save.\n", ch );
	    return;
	  }
	  send_to_char( "Folding...\n", ch );
	  bool saved = fold_area_file( tarea, tarea->filename, !str_cmp( argstr, "remproto" ) );
	  send_to_char( saved ? "Done.\n" : "Area save failed.\n", ch );
	  return;
	}
    }
    send_to_char( "No such area exists.\n", ch );
    return;
}

extern int top_area;

void write_area_list( GameContext *game)
{
    AREA_DATA *tarea;
    FILE *fpout;

    fpout = fopen( AREA_LIST, "w" );
    if ( !fpout )
    {
	bug( "FATAL: cannot open area.lst for writing!\n" );
 	return;
    }	  
    fprintf( fpout, "help.are\n" );
    for ( tarea = first_area; tarea; tarea = tarea->next )
	if ( str_cmp( tarea->filename, "help.are" ) )
	    fprintf( fpout, "%s\n", tarea->filename );
    fprintf( fpout, "$\n" );
    FCLOSE( fpout );
}

/*
 * A complicated to use command as it currently exists.		-Thoric
 * Once area->author and area->name are cleaned up... it will be easier
 */
void do_installarea( CHAR_DATA *ch, char *argument )
{
    AREA_DATA	*tarea;
    std::string arg;
    std::string buf;
	std::string argstr = argument;
    int		num;
    DESCRIPTOR_DATA *d;

    argstr = one_argument( argstr, arg );
    if ( arg.empty() )
    {
	send_to_char( "Syntax: installarea <filename> [Area title]\n", ch );
	return;
    }

	if (!ch->game)
	{
	    send_to_char( "You must be in a game to install an area.\n", ch );
	    return;
	}

    for ( tarea = first_build; tarea; tarea = tarea->next )
    {
	if ( !str_cmp( tarea->filename, arg ) )
	{
	  char *old_name = tarea->name;
	  if ( !argstr.empty() )
	    tarea->name = str_dup( argstr );

	  /* Fold area with install flag -- auto-removes prototype flags */
	  send_to_char( "Saving and installing file...\n", ch );
	  if ( !fold_area_file( tarea, tarea->filename, TRUE ) )
	  {
	    if ( !argstr.empty() )
	    {
	      STR_DISPOSE( tarea->name );
	      tarea->name = old_name;
	    }
	    send_to_char( "Area installation failed.\n", ch );
	    return;
	  }
	  if ( !argstr.empty() )
	    STR_DISPOSE( old_name );

	  /* Remove from prototype area list */
	  UNLINK( tarea, first_build, last_build, next, prev );

	  /* Add to real area list */
	  LINK( tarea, first_area, last_area, next, prev );

	  /* Fix up author if online */
	  for ( d = first_descriptor; d; d = d->next )
	    if ( d->character
	    &&   d->character->pcdata
	    &&   d->character->pcdata->area == tarea )
	    {
		/* remove area from author */
		d->character->pcdata->area = NULL;
		/* clear out author vnums  */
		d->character->pcdata->r_range_lo = 0;
		d->character->pcdata->r_range_hi = 0;
		d->character->pcdata->o_range_lo = 0;
		d->character->pcdata->o_range_hi = 0;
		d->character->pcdata->m_range_lo = 0;
		d->character->pcdata->m_range_hi = 0;
	    }

	  top_area++;
	  send_to_char( "Writing area.lst...\n", ch );
	  write_area_list( ch->game );
	  send_to_char( "Resetting new area.\n", ch );
	  num = tarea->nplayer;
	  tarea->nplayer = 0;
	  reset_area( ch->game, tarea );
	  tarea->nplayer = num;
	  send_to_char( "Renaming author's building file.\n", ch );
	  buf = std::string(BUILD_DIR) + tarea->filename + ".installed";
	  arg = std::string(BUILD_DIR) + tarea->filename;
	  rename( arg.c_str(), buf.c_str() );
	  send_to_char( "Done.\n", ch );
	  return;
	}
    }
    send_to_char( "No such area exists.\n", ch );
    return;
}

void add_reset_nested( AREA_DATA *tarea, OBJ_DATA *obj )
{
   int limit;

   for ( obj = obj->first_content; obj; obj = obj->next_content )
   {
	limit = obj->pIndexData->count;
	if ( limit < 1 )
	  limit = 1;
	add_reset( tarea, 'P', 1, obj->pIndexData->vnum, limit,
				 obj->in_obj->pIndexData->vnum );
	if ( obj->first_content )
	  add_reset_nested( tarea, obj );						
   }
}


/*
 * Parse a reset command string into a reset_data structure
 */
RESET_DATA *parse_reset( AREA_DATA *tarea, const std::string& argument, CHAR_DATA *ch )
{
	std::string arg1;
	std::string arg2;
	std::string arg3;
	std::string arg4;
	std::string argstr = argument;
	char letter;
	int extra, val1, val2, val3;
	int value;
	ROOM_INDEX_DATA *room;
	EXIT_DATA	*pexit;

	argstr = one_argument( argstr, arg1 );
	argstr = one_argument( argstr, arg2 );
	argstr = one_argument( argstr, arg3 );
	argstr = one_argument( argstr, arg4 );
	extra = 0; letter = '*';
	val1 = strtoi( arg2 );
	val2 = strtoi( arg3 );
	val3 = strtoi( arg4 );
	if ( arg1.empty() )
	{
	   send_to_char( "Reset commands: mob obj give equip door rand trap hide.\n", ch );
	   return NULL;
	}

	if ( !str_cmp( arg1, "hide" ) )
	{
	    if ( arg2.empty() )
		val1 = 0;
	    else if ( !get_obj_index(val1) )
	    {
		send_to_char( "Reset: HIDE: no such object\n", ch );
		return NULL;
	    }
	    extra = 1;
	    val2 = 0;
	    val3 = 0;
	    letter = 'H';
	}
	else
	if ( arg2.empty() )
	{
	    send_to_char( "Reset: not enough arguments.\n", ch );
	    return NULL;
	}
	else
	if ( val1 < 1 || val1 > 2097152000 )
	{
	    send_to_char( "Reset: value out of range.\n", ch );
	    return NULL;
	}
	else
	if ( !str_cmp( arg1, "mob" ) )
	{
	    if ( !get_mob_index(val1) )
	    {
		send_to_char( "Reset: MOB: no such mobile\n", ch );
		return NULL;
	    }
	    if ( !get_room_index(val2) )
	    {
		send_to_char( "Reset: MOB: no such room\n", ch );
		return NULL;
	    }
	    if ( val3 < 1 )
		val3 = 1;
	    letter = 'M';
	}
	else
	if ( !str_cmp( arg1, "obj" ) )
	{
	    if ( !get_obj_index(val1) )
	    {
		send_to_char( "Reset: OBJ: no such object\n", ch );
		return NULL;
	    }
	    if ( !get_room_index(val2) )
	    {
		send_to_char( "Reset: OBJ: no such room\n", ch );
		return NULL;
	    }
	    if ( val3 < 1 )
		val3 = 1;
	    letter = 'O';
	}
	else
	if ( !str_cmp( arg1, "give" ) )
	{
	    if ( !get_obj_index(val1) )
	    {
		send_to_char( "Reset: GIVE: no such object\n", ch );
		return NULL;
	    }
	    if ( val2 < 1 )
		val2 = 1;
	    val3 = val2;
	    val2 = 0;
	    extra = 1;
	    letter = 'G';
	}
	else
	if ( !str_cmp( arg1, "equip" ) )
	{
	    if ( !get_obj_index(val1) )
	    {
		send_to_char( "Reset: EQUIP: no such object\n", ch );
		return NULL;
	    }
	    if ( !is_number(arg3) )
		val2 = get_wearloc(arg3);
	    if ( !is_valid_wear_location( val2 ) )
	    {
		send_to_char( "Reset: EQUIP: invalid wear location\n", ch );
		return NULL;
	    }
	    if ( val3 < 1 )
	      val3 = 1;
	    extra  = 1;
	    letter = 'E';
	}
	else
	if ( !str_cmp( arg1, "put" ) )
	{
	    if ( !get_obj_index(val1) )
	    {
		send_to_char( "Reset: PUT: no such object\n", ch );
		return NULL;
	    }
	    if ( val2 > 0 && !get_obj_index(val2) )
	    {
		send_to_char( "Reset: PUT: no such container\n", ch );
		return NULL;
	    }
	    extra = UMAX(val3, 0);
	    argstr = one_argument(argstr, arg4);
	    val3 = (is_number(arg4) ? strtoi(arg4) : 0);
	    if ( val3 < 0 )
		val3 = 0;
	    letter = 'P';
	}
	else
	if ( !str_cmp( arg1, "door" ) )
	{
	    if ( (room = get_room_index(val1)) == NULL )
	    {
		send_to_char( "Reset: DOOR: no such room\n", ch );
		return NULL;
	    }
	    if ( val2 < 0 || val2 > 9 )
	    {
		send_to_char( "Reset: DOOR: invalid exit\n", ch );
		return NULL;
	    }
	    if ( (pexit = get_exit(room, val2)) == NULL
	    ||   !IS_SET( pexit->exit_info, EX_ISDOOR ) )
	    {
		send_to_char( "Reset: DOOR: no such door\n", ch );
		return NULL;
	    }
	    if ( val3 < 0 || val3 > 2 )
	    {
		send_to_char( "Reset: DOOR: invalid door state (0 = open, 1 = close, 2 = lock)\n", ch );
		return NULL;
	    }
	    letter = 'D';
	    value = val3;
	    val3  = val2;
	    val2  = value;
	}
	else
	if ( !str_cmp( arg1, "rand" ) )
	{
	    if ( !get_room_index(val1) )
	    {
		send_to_char( "Reset: RAND: no such room\n", ch );
		return NULL;
	    }
	    if ( val2 < 0 || val2 > 9 )
	    {
		send_to_char( "Reset: RAND: invalid max exit\n", ch );
		return NULL;
	    }
	    val3 = val2;
	    val2 = 0;
	    letter = 'R';
	}
	else
	if ( !str_cmp( arg1, "trap" ) )
	{
	    if ( val2 < 1 || val2 > MAX_TRAPTYPE )
	    {
		send_to_char( "Reset: TRAP: invalid trap type\n", ch );
		return NULL;
	    }
	    if ( val3 < 0 || val3 > 10000 )
	    {
		send_to_char( "Reset: TRAP: invalid trap charges\n", ch );
		return NULL;
	    }
	    while ( !argstr.empty() )
	    {
		argstr = one_argument( argstr, arg4 );
		value = get_trapflag( arg4 );
		if ( value >= 0 && value < 32 )
		    SET_BIT( extra, 1U << value );
		else
		{
		    send_to_char( "Reset: TRAP: bad flag\n", ch );
		    return NULL;
		}
	    }
	    if ( IS_SET(extra, TRAP_ROOM) && IS_SET(extra, TRAP_OBJ) )
	    {
		send_to_char( "Reset: TRAP: Must specify room OR object, not both!\n", ch );
		return NULL;
	    }
	    if ( IS_SET(extra, TRAP_ROOM) && !get_room_index(val1) )
	    {
		send_to_char( "Reset: TRAP: no such room\n", ch );
		return NULL;
	    }
	    if ( IS_SET(extra, TRAP_OBJ)  && val1>0 && !get_obj_index(val1) )
	    {
		send_to_char( "Reset: TRAP: no such object\n", ch );
		return NULL;
	    }
	    if (!IS_SET(extra, TRAP_ROOM) && !IS_SET(extra, TRAP_OBJ) )
	    {
		send_to_char( "Reset: TRAP: Must specify ROOM or OBJECT\n", ch );
		return NULL;
	    }
	    /* fix order */
	    value = val1;
	    val1  = val2;
	    val2  = value;
	    letter = 'T';
	}
	if ( letter == '*' )
	    return NULL;
	else
	    return make_reset( letter, extra, val1, val3, val2 );
}

void do_astat( CHAR_DATA *ch, char *argument )
{
    AREA_DATA *tarea;
    bool proto, found;
    int count;
 

    found = FALSE; proto = FALSE;
    for ( tarea = first_area; tarea; tarea = tarea->next )
	if ( !str_cmp( tarea->filename, argument ) )
	{
	  found = TRUE;
	  break;
	}

    if ( !found )
      for ( tarea = first_build; tarea; tarea = tarea->next )
	if ( !str_cmp( tarea->filename, argument ) )
	{
	  found = TRUE;
	  proto = TRUE;
	  break;
	}

    if ( !found )
    {
      if ( argument && argument[0] != '\0' ) 
      {
 	send_to_char( "Area not found.  Check 'zones'.\n", ch );
	return;
      }
      else
      {
        tarea = ch->in_room->area;
      }
    }

    ch_printf( ch, "Name: %s\nFilename: %-20s  Prototype: %s\n",
			tarea->name,
			tarea->filename,
			proto ? "yes" : "no" );
    if ( !proto )
    {
	ch_printf( ch, "Max players: %d  IllegalPks: %d  Credits Looted: %d\n",
			tarea->max_players,
			tarea->illegal_pk,
			tarea->gold_looted );
	if ( tarea->high_economy )
	   ch_printf( ch, "Area economy: %d billion and %d credits.\n",
			tarea->high_economy,
			tarea->low_economy );
	else
	   ch_printf( ch, "Area economy: %d credits.\n",
			tarea->low_economy );

        send_to_char( "Production Values: ", ch );
	for( count = 0; count < 8; count++ )
	   ch_printf( ch, "%d ", tarea->production[count] );
        send_to_char( "\n", ch );
        send_to_char( "Depletion Values: ", ch );
	for( count = 0; count < 8; count++ )
	   ch_printf( ch, "%d ", tarea->depletion[count] );
        send_to_char( "\n", ch );
        send_to_char( "Current Supply Values: ", ch );
	for( count = 0; count < 8; count++ )
	   ch_printf( ch, "%d ", tarea->supply[count] );
        send_to_char( "\n", ch );
	
	
        if ( tarea->planet )
	   ch_printf( ch, "Planet: %s.\n",
			tarea->planet->name );
	ch_printf( ch, "Mdeaths: %d  Mkills: %d  Pdeaths: %d  Pkills: %d\n",
			tarea->mdeaths,
			tarea->mkills,
			tarea->pdeaths,
			tarea->pkills );
    }
    ch_printf( ch, "Author: %s\nAge: %d   Number of players: %d\n",
			tarea->author,
			tarea->age,
			tarea->nplayer );
    ch_printf( ch, "Area flags: %s\n", flag_string(tarea->flags, area_flags) );
    ch_printf( ch, "low_room: %5d  hi_room: %d\n",
			tarea->low_r_vnum,
			tarea->hi_r_vnum );
    ch_printf( ch, "low_obj : %5d  hi_obj : %d\n",
			tarea->low_o_vnum,
			tarea->hi_o_vnum );
    ch_printf( ch, "low_mob : %5d  hi_mob : %d\n",
			tarea->low_m_vnum,
			tarea->hi_m_vnum );
    ch_printf( ch, "soft range: %d - %d.  hard range: %d - %d.\n",
			tarea->low_soft_range, 
			tarea->hi_soft_range,
			tarea->low_hard_range, 
			tarea->hi_hard_range );
    ch_printf( ch, "Resetmsg: %s\n", tarea->resetmsg ? tarea->resetmsg
						: "(default)" ); /* Rennard */
    ch_printf( ch, "Reset frequency: %d minutes.\n",
		tarea->reset_frequency ? tarea->reset_frequency : 15 );
}


void do_aset( CHAR_DATA *ch, char *argument )
{
    AREA_DATA *tarea;
    std::string arg1;
    std::string arg2;
    std::string arg3;
	std::string argstr = argument;
    bool found, proto;
    int vnum, value, type;
    
    argstr = one_argument( argstr, arg1 );
    argstr = one_argument( argstr, arg2 );
    vnum = strtoi( argstr );

    if ( arg1.empty() || arg2.empty() )
    {
	send_to_char( "Usage: aset <area filename> <field> <value>\n", ch );
	send_to_char( "\nField being one of:\n", ch );
	send_to_char( "  low_room hi_room low_obj hi_obj low_mob hi_mob\n", ch );
	send_to_char( "  name filename low_soft hi_soft low_hard hi_hard\n", ch );
	send_to_char( "  author resetmsg resetfreq flags planet\n", ch );
	return;
    }

    found = FALSE; proto = FALSE;
    for ( tarea = first_area; tarea; tarea = tarea->next )
	if ( !str_cmp( tarea->filename, arg1 ) )
	{
	  found = TRUE;
	  break;
	}

    if ( !found )
      for ( tarea = first_build; tarea; tarea = tarea->next )
	if ( !str_cmp( tarea->filename, arg1 ) )
	{
	  found = TRUE;
	  proto = TRUE;
	  break;
	}

    if ( !found )
    {
	send_to_char( "Area not found.\n", ch );
	return;
    }

   if( !str_cmp( arg2, "name" ) )
   {
      AREA_DATA *uarea;

      if( argstr.empty() )
      {
         send_to_char( "You can't set an area's name to nothing.\n", ch );
         return;
      }

      for( uarea = first_area; uarea; uarea = uarea->next )
      {
         if( !str_cmp( uarea->name, argstr ) )
         {
            send_to_char( "There is already an installed area with that name.\n", ch );
            return;
         }
      }

      for( uarea = first_build; uarea; uarea = uarea->next )
      {
         if( !str_cmp( uarea->name, argstr ) )
         {
            send_to_char( "There is already a prototype area with that name.\n", ch );
            return;
         }
      }
      STR_DISPOSE( tarea->name );
      tarea->name = str_dup( argstr );
      send_to_char( "Done.\n", ch );
      return;
   }

    if ( !str_cmp( arg2, "planet" ) )
    {
        PLANET_DATA *planet;
        planet = get_planet(argstr);
        if (planet)
        {
           if (tarea->planet)
           {
               PLANET_DATA *old_planet;
               
               old_planet=tarea->planet;
               UNLINK(tarea, old_planet->first_area, old_planet->last_area, next_on_planet, prev_on_planet);
           }
           tarea->planet=planet;
           LINK(tarea, planet->first_area, planet->last_area, next_on_planet, prev_on_planet);
           save_planet(planet);
        }
	return;
    }

   if( !str_cmp( arg2, "filename" ) )
   {
      char filename[256];

      if( proto )
      {
         send_to_char( "You should only change the filename of installed areas.\n", ch );
         return;
      }

      if( !is_valid_filename( ch, "", argstr ) )
         return;

      strncpy( filename, tarea->filename, 256 );
      STR_DISPOSE( tarea->filename );
      tarea->filename = str_dup( argstr );
      rename( filename, tarea->filename );
      write_area_list( ch->game );
      send_to_char( "Done.\n", ch );
      return;
   }

    if ( !str_cmp( arg2, "low_economy" ) )
    {
	tarea->low_economy = vnum;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "high_economy" ) )
    {
	tarea->high_economy = vnum;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "low_room" ) )
    {
	tarea->low_r_vnum = vnum;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "hi_room" ) )
    {
	tarea->hi_r_vnum = vnum;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "low_obj" ) )
    {
	tarea->low_o_vnum = vnum;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "hi_obj" ) )
    {
	tarea->hi_o_vnum = vnum;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "low_mob" ) )
    {
	tarea->low_m_vnum = vnum;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "hi_mob" ) )
    {
	tarea->hi_m_vnum = vnum;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "low_soft" ) )
    {
	if ( vnum < 0 || vnum > MAX_LEVEL )
        {
	    send_to_char( "That is not an acceptable value.\n", ch);
	    return;
	}

	tarea->low_soft_range = vnum;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "hi_soft" ) )
    {
	if ( vnum < 0 || vnum > MAX_LEVEL )
        {
	    send_to_char( "That is not an acceptable value.\n", ch);
	    return;
	}

	tarea->hi_soft_range = vnum;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "low_hard" ) )
    {
	if ( vnum < 0 || vnum > MAX_LEVEL )
        {
	    send_to_char( "That is not an acceptable value.\n", ch);
	    return;
	}

	tarea->low_hard_range = vnum;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "hi_hard" ) )
    {
	if ( vnum < 0 || vnum > MAX_LEVEL )
        {
	    send_to_char( "That is not an acceptable value.\n", ch);
	    return;
	}

	tarea->hi_hard_range = vnum;
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "author" ) )
    {
	STRFREE( tarea->author );
	tarea->author = STRALLOC( argstr );
	send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "resetmsg" ) )
    {
        if ( tarea->resetmsg )
          STR_DISPOSE( tarea->resetmsg );
        if ( str_cmp( argstr, "clear" ) )
          tarea->resetmsg = str_dup( argstr );
        send_to_char( "Done.\n", ch );
        return;
    } /* Rennard */

    if ( !str_cmp( arg2, "resetfreq" ) )
    {
	tarea->reset_frequency = vnum;
        send_to_char( "Done.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "supply" ) )
    {
        if ( !argstr.empty() )
          argstr = one_argument( argstr, arg3 );
        type = strtoi(arg3);
        vnum = strtoi(argstr);
	if ( type > 0 && type <= 8 )
	{
	  tarea->supply[type-1] = vnum;
          send_to_char( "Done.\n", ch );
        }
        else
          send_to_char( "Syntax: aset <area> supply <type 1-8> <value>.\n", ch );
        return;
    }

    if ( !str_cmp( arg2, "depletion" ) )
    {
        if ( !argstr.empty() )
          argstr = one_argument( argstr, arg3 );
        type = strtoi(arg3);
        vnum = strtoi(argstr);
	if ( type > 0 && type <= 8 )
	{
	  tarea->depletion[type-1] = vnum;
          send_to_char( "Done.\n", ch );
        }
        else
          send_to_char( "Syntax: aset <area> depletion <type 1-8> <value>.\n", ch );
        return;
    }

    if ( !str_cmp( arg2, "production" ) )
    {
        if ( !argstr.empty() )
		   argstr = one_argument( argstr, arg3 );
        type = strtoi(arg3);
        vnum = strtoi(argstr);
	if ( type > 0 && type <= 8 )
	{
	  tarea->production[type-1] = vnum;
          send_to_char( "Done.\n", ch );
        }
        else
          send_to_char( "Syntax: aset <area> production <type 1-8> <value>.\n", ch );
        return;
    }

    if ( !str_cmp( arg2, "flags" ) )
    {
	if ( argstr.empty() )
	{
	   send_to_char( "Usage: aset <filename> flags <flag> [flag]...\n", ch );
	   return;
	}
	while ( !argstr.empty() )
	{
	   argstr = one_argument( argstr, arg3 );
	   value = get_areaflag( arg3 );
	   if ( value < 0 || value > 31 )
	     ch_printf( ch, "Unknown flag: %s\n", arg3.c_str() );
	   else
	   {
           if ( IS_SET( tarea->flags, 1U << value ) )
	         REMOVE_BIT( tarea->flags, 1U << value );
	       else
	         SET_BIT( tarea->flags, 1U << value );
	   }
        }
        return;
    }

    {
	char empty[] = "";
	do_aset( ch, empty );
    }
    return;
}


void do_rlist( CHAR_DATA *ch, char *argument )
{
    ROOM_INDEX_DATA	*room;
    int			 vnum;
    std::string arg1;
    std::string arg2;
	std::string argstr = argument;
    AREA_DATA		*tarea;
    int lrange;
    int trange;

    if ( IS_NPC(ch) || get_trust( ch ) < LEVEL_AVATAR || !ch->pcdata
    || ( !ch->pcdata->area && get_trust( ch ) < LEVEL_GREATER ) )
    {
	send_to_char( "You don't have an assigned area.\n", ch );
	return;
    }

    tarea = ch->pcdata->area;
    argstr = one_argument( argstr, arg1 );
    argstr = one_argument( argstr, arg2 );

    if ( tarea )
    {
      if ( arg1.empty() )		/* cleaned a big scary mess */
        lrange = tarea->low_r_vnum;	/* here.	    -Thoric */
      else
        lrange = strtoi( arg1 );
      if ( arg2.empty() )
        trange = tarea->hi_r_vnum;
      else
        trange = strtoi(arg2);

      if ( ( lrange < tarea->low_r_vnum || trange > tarea->hi_r_vnum )
  	&& get_trust( ch ) < LEVEL_GREATER )
      {
	send_to_char("That is out of your vnum range.\n", ch);
	return;
      }
    }
   else
    {
      lrange = ( is_number( arg1 ) ? strtoi( arg1 ) : 1 );
      trange = ( is_number( arg2 ) ? strtoi( arg2 ) : 1 );
    }

    for ( vnum = lrange; vnum <= trange; vnum++ )
    {
	if ( (room = get_room_index( vnum )) == NULL )
	  continue;
	pager_printf( ch, "%5d) %s\n", vnum, room->name );
    }
    return;
}

void do_olist( CHAR_DATA *ch, char *argument )
{
    OBJ_INDEX_DATA	*obj;
    int			 vnum;
    AREA_DATA		*tarea;
    std::string arg1;
    std::string arg2;
    std::string argstr = argument;
    int lrange;
    int trange;

    /*
     * Greater+ can list out of assigned range - Tri (mlist/rlist as well)
     */
    if ( IS_NPC(ch) || get_trust( ch ) < LEVEL_CREATOR || !ch->pcdata
    || ( !ch->pcdata->area && get_trust( ch ) < LEVEL_GREATER ) )
    {
	send_to_char( "You don't have an assigned area.\n", ch );
	return;
    }
    tarea = ch->pcdata->area;
    argstr = one_argument( argstr, arg1 );
    argstr = one_argument( argstr, arg2 );

    if ( tarea )
    {
      if ( arg1.empty() )		/* cleaned a big scary mess */
        lrange = tarea->low_o_vnum;	/* here.	    -Thoric */
      else
        lrange = strtoi( arg1 );
      if ( arg2.empty() )
        trange = tarea->hi_o_vnum;
      else
        trange = strtoi(arg2);

      if ((lrange < tarea->low_o_vnum || trange > tarea->hi_o_vnum)
      &&   get_trust( ch ) < LEVEL_GREATER )
      {
	send_to_char("That is out of your vnum range.\n", ch);
	return;
      }
    }
   else
    {
      lrange = ( is_number( arg1 ) ? strtoi( arg1 ) : 1 );
      trange = ( is_number( arg2 ) ? strtoi( arg2 ) : 3 );
    }

    for ( vnum = lrange; vnum <= trange; vnum++ )
    {
	if ( (obj = get_obj_index( vnum )) == NULL )
	  continue;
	pager_printf( ch, "%5d) %-20s (%s)\n", vnum,
					     obj->name,
					     obj->short_descr );
    }
    return;
}

void do_mlist( CHAR_DATA *ch, char *argument )
{
    MOB_INDEX_DATA	*mob;
    int			 vnum;
    AREA_DATA		*tarea;
    std::string arg1;
    std::string arg2;
    std::string argstr = argument;
    int lrange;
    int trange;

    if ( IS_NPC(ch) || get_trust( ch ) < LEVEL_CREATOR || !ch->pcdata
    ||  ( !ch->pcdata->area && get_trust( ch ) < LEVEL_GREATER ) )
    {
	send_to_char( "You don't have an assigned area.\n", ch );
	return;
    }

    tarea = ch->pcdata->area;
    argstr = one_argument( argstr, arg1 );
    argstr = one_argument( argstr, arg2 );

    if ( tarea )
    {
      if ( arg1.empty() )		/* cleaned a big scary mess */
        lrange = tarea->low_m_vnum;	/* here.	    -Thoric */
      else
        lrange = strtoi( arg1 );
      if ( arg2.empty() )
        trange = tarea->hi_m_vnum;
      else
        trange = strtoi( arg2 );

      if ( ( lrange < tarea->low_m_vnum || trange > tarea->hi_m_vnum )
	&& get_trust( ch ) < LEVEL_GREATER )
      {
  	send_to_char("That is out of your vnum range.\n", ch);
	return;
      }
    }
    else
    {
      lrange = ( is_number( arg1 ) ? strtoi( arg1 ) : 1 );
      trange = ( is_number( arg2 ) ? strtoi( arg2 ) : 1 );
    }
    
    for ( vnum = lrange; vnum <= trange; vnum++ )
    {
	  if ( (mob = get_mob_index( vnum )) == NULL )
	    continue;
	  pager_printf( ch, "%5d) %-20s '%s'\n", vnum,
					 mob->player_name,
					 mob->short_descr );
    }
}

void mpedit( CHAR_DATA *ch, MPROG_DATA *mprg, int mptype, std::string& argument )
{
	if ( mptype >= 0 && mptype < 32 )
	{
	  mprg->type = static_cast<int>(1U << mptype);
	  if ( mprg->arglist )
	    STRFREE( mprg->arglist );
	  mprg->arglist = STRALLOC( argument );
	}
	ch->substate = SUB_MPROG_EDIT;
	ch->dest_buf = mprg;
	if ( !mprg->comlist )
	   mprg->comlist = STRALLOC( "" );
	start_editing( ch, mprg->comlist );
	return;
}

/*
 * Mobprogram editing - cumbersome				-Thoric
 */
void do_mpedit( CHAR_DATA *ch, char *argument )
{
    std::string arg1;
    std::string arg2;
    std::string arg3;
    std::string arg4;
	std::string argstr = argument;
    CHAR_DATA  *victim;
    MPROG_DATA *mprog, *mprg, *mprg_next;
    int value, mptype, cnt;

    if ( IS_NPC( ch ) )
    {
	send_to_char( "Mob's can't mpedit\n", ch );
	return;    
    }

    if ( !ch->desc || ch->desc->closing || ch->desc->write_failed )
    {
	send_to_char( "You have no descriptor\n", ch );
	return;
    }

    switch( ch->substate )
    {
	default:
	  break;
	case SUB_RESTRICTED:
		send_to_char( "You can't use this command from within another command.\n", ch );
		return;	  
	case SUB_MPROG_EDIT:
	  if ( !ch->dest_buf )
	  {
		send_to_char( "Fatal error: report to Thoric.\n", ch );
		bug( "do_mpedit: sub_mprog_edit: NULL ch->dest_buf" );
		ch->substate = SUB_NONE;
		return;
	  }
	  mprog	 = (MPROG_DATA *) ch->dest_buf;
	  if ( mprog->comlist )
	    STRFREE( mprog->comlist );
	  mprog->comlist = copy_buffer( ch );
	  stop_editing( ch );
	  return;
    }

    smash_tilde( argstr );
    argstr = one_argument( argstr, arg1 );
    argstr = one_argument( argstr, arg2 );
    argstr = one_argument( argstr, arg3 );
    value = strtoi( arg3 );

    if ( arg1.empty() || arg2.empty() )
    {
	send_to_char( "Syntax: mpedit <victim> <command> [number] <program> <value>\n", ch );
	send_to_char( "\n",						ch );
	send_to_char( "Command being one of:\n",			ch );
	send_to_char( "  add delete insert edit list\n",		ch );
	send_to_char( "Program being one of:\n",			ch );
	send_to_char( "  act speech rand fight hitprcnt greet allgreet\n", ch );
	send_to_char( "  entry give bribe death time hour script\n",	ch );
	return;
    }

    if ( get_trust( ch ) < LEVEL_GOD )
    {
      if ( ( victim = get_char_room( ch, arg1 ) ) == NULL )
      {
	send_to_char( "They aren't here.\n", ch );
	return;
      }
    }
    else
    {
      if ( ( victim = get_char_world( ch, arg1 ) ) == NULL )
      {
	send_to_char( "No one like that in all the realms.\n", ch );
	return;
      }
    }

    if ( get_trust( ch ) < get_trust( victim ) || !IS_NPC(victim) )
    {
	send_to_char( "You can't do that!\n", ch );
	return;
    }

    if ( !can_mmodify( ch, victim ) )
	return;

    if ( !BV_IS_SET( victim->act, ACT_PROTOTYPE ) )
    {
	send_to_char( "A mobile must have a prototype flag to be mpset.\n", ch );
	return;
    }

    mprog = victim->pIndexData->mudprogs;

    set_char_color( AT_GREEN, ch );

    if ( !str_cmp( arg2, "list" ) )
    {
	cnt = 0;
	if ( !mprog )
	{
	   send_to_char( "That mobile has no mob programs.\n", ch );
	   return;
	}
	for ( mprg = mprog; mprg; mprg = mprg->next )
	  ch_printf( ch, "%d>%s %s\n%s\n",
	      ++cnt,
	      mprog_type_to_name( mprg->type ),
	      mprg->arglist,
	      mprg->comlist );
	return;
    }

    if ( !str_cmp( arg2, "edit" ) )
    {
	if ( !mprog )
	{
	   send_to_char( "That mobile has no mob programs.\n", ch );
	   return;
	}
	argstr = one_argument( argstr, arg4 );
	if ( !arg4.empty() )
	{
	  mptype = get_mpflag( arg4 );
	  if ( mptype == -1 )
	  {
	    send_to_char( "Unknown program type.\n", ch );
	    return;
	  }
	}
	else
	  mptype = -1;
	if ( value < 1 )
	{
	   send_to_char( "Program not found.\n", ch );
	   return;
	}
	cnt = 0;
	for ( mprg = mprog; mprg; mprg = mprg->next )
	{
	   if ( ++cnt == value )
	   {
		mpedit( ch, mprg, mptype, argstr );
		victim->pIndexData->progtypes = 0;
		for ( mprg = mprog; mprg; mprg = mprg->next )
		   victim->pIndexData->progtypes |= mprg->type;
		return;
	   }
	}
	send_to_char( "Program not found.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "delete" ) )
    {
	int num;
	bool found;

	if ( !mprog )
	{
	   send_to_char( "That mobile has no mob programs.\n", ch );
	   return;
	}
	argstr = one_argument( argstr, arg4 );
	if ( value < 1 )
	{
	   send_to_char( "Program not found.\n", ch );
	   return;
	}
	cnt = 0; found = FALSE;
	for ( mprg = mprog; mprg; mprg = mprg->next )
	{
	   if ( ++cnt == value )
	   {
		mptype = mprg->type;
		found = TRUE;
		break;
	   }
	}
	if ( !found )
	{
	   send_to_char( "Program not found.\n", ch );
	   return;
	}
	cnt = num = 0;
	for ( mprg = mprog; mprg; mprg = mprg->next )
	   if ( IS_SET( mprg->type, mptype ) )
	     num++;
	if ( value == 1 )
	{
	   mprg_next = victim->pIndexData->mudprogs;
	   victim->pIndexData->mudprogs = mprg_next->next;
	}
	else
	for ( mprg = mprog; mprg; mprg = mprg_next )
	{
	   mprg_next = mprg->next;
	   if ( ++cnt == (value - 1) )
	   {
		mprg->next = mprg_next->next;
		break;
	   }
	}
	invalidate_mprog_editors( mprg_next );
	STRFREE( mprg_next->arglist );
	STRFREE( mprg_next->comlist );
	DISPOSE( mprg_next );
	if ( num <= 1 )
	  REMOVE_BIT( victim->pIndexData->progtypes, mptype );
	send_to_char( "Program removed.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "insert" ) )
    {
	if ( !mprog )
	{
	   send_to_char( "That mobile has no mob programs.\n", ch );
	   return;
	}
	argstr = one_argument( argstr, arg4 );
	mptype = get_mpflag( arg4 );
	if ( mptype == -1 )
	{
	   send_to_char( "Unknown program type.\n", ch );
	   return;
	}
	if ( value < 1 )
	{
	   send_to_char( "Program not found.\n", ch );
	   return;
	}
	if ( value == 1 )
	{
	   CREATE( mprg, MPROG_DATA, 1 );
	   victim->pIndexData->progtypes |= static_cast<int>( 1U << mptype );
	   mpedit( ch, mprg, mptype, argstr );
	   mprg->next = mprog;
	   victim->pIndexData->mudprogs = mprg;
	   return;
	}
	cnt = 1;
	for ( mprg = mprog; mprg; mprg = mprg->next )
	{
	   if ( ++cnt == value && mprg->next )
	   {
		CREATE( mprg_next, MPROG_DATA, 1 );
		victim->pIndexData->progtypes |= static_cast<int>( 1U << mptype );
		mpedit( ch, mprg_next, mptype, argstr );
		mprg_next->next = mprg->next;
		mprg->next	= mprg_next;
		return;
	   }
	}
	send_to_char( "Program not found.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "add" ) )
    {
	mptype = get_mpflag( arg3 );
	if ( mptype < 0 || mptype >= 32 )
	{
	   send_to_char( "Unknown program type.\n", ch );
	   return;
	}
	if ( mprog != NULL )
	  for ( ; mprog->next; mprog = mprog->next );
	CREATE( mprg, MPROG_DATA, 1 );
	if ( mprog )
	  mprog->next			= mprg;
	else
	  victim->pIndexData->mudprogs	= mprg;
	victim->pIndexData->progtypes	|= static_cast<int>( 1U << mptype );
	mpedit( ch, mprg, mptype, argstr );
	mprg->next = NULL;
	return;
    }

    {
	char empty[] = "";
	do_mpedit( ch, empty );
    }
}

void do_opedit( CHAR_DATA *ch, char *argument )
{
    std::string arg1;
    std::string arg2;
    std::string arg3;
    std::string arg4;
	std::string argstr = argument;
    OBJ_DATA   *obj;
    MPROG_DATA *mprog, *mprg, *mprg_next;
    int value, mptype, cnt;

    if ( IS_NPC( ch ) )
    {
	send_to_char( "Mob's can't opedit\n", ch );
	return;    
    }

    if ( !ch->desc || ch->desc->closing || ch->desc->write_failed )
    {
	send_to_char( "You have no descriptor\n", ch );
	return;
    }

    switch( ch->substate )
    {
	default:
	  break;
	case SUB_RESTRICTED:
		send_to_char( "You can't use this command from within another command.\n", ch );
		return;	  
	case SUB_MPROG_EDIT:
	  if ( !ch->dest_buf )
	  {
		send_to_char( "Fatal error: report to Thoric.\n", ch );
		bug( "do_opedit: sub_oprog_edit: NULL ch->dest_buf" );
		ch->substate = SUB_NONE;
		return;
	  }
	  mprog	 = (MPROG_DATA *) ch->dest_buf;
	  if ( mprog->comlist )
	    STRFREE( mprog->comlist );
	  mprog->comlist = copy_buffer( ch );
	  stop_editing( ch );
	  return;
    }

    smash_tilde( argstr );
    argstr = one_argument( argstr, arg1 );
    argstr = one_argument( argstr, arg2 );
    argstr = one_argument( argstr, arg3 );
    value = strtoi( arg3 );

    if ( arg1.empty() || arg2.empty() )
    {
	send_to_char( "Syntax: opedit <object> <command> [number] <program> <value>\n", ch );
	send_to_char( "\n",						ch );
	send_to_char( "Command being one of:\n",			ch );
	send_to_char( "  add delete insert edit list\n",		ch );
	send_to_char( "Program being one of:\n",			ch );
	send_to_char( "  act speech rand wear remove sac zap get\n",  ch );
	send_to_char( "  drop damage repair greet exa use\n",ch );
	send_to_char( "  pull push (for levers,pullchains,buttons)\n",ch );
	send_to_char( "\n", ch);
	send_to_char( "Object should be in your inventory to edit.\n",ch);
	return;
    }

    if ( get_trust( ch ) < LEVEL_GOD )
    {
      if ( ( obj = get_obj_carry( ch, arg1 ) ) == NULL )
      {
	send_to_char( "You aren't carrying that.\n", ch );
	return;
      }
    }
    else
    {
      if ( ( obj = get_obj_world( ch, arg1 ) ) == NULL )
      {
	send_to_char( "Nothing like that in all the realms.\n", ch );
	return;
      }
    }

    if ( !can_omodify( ch, obj ) )
	return;

    if ( !IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
    {
	send_to_char( "An object must have a prototype flag to be opset.\n", ch );
	return;
    }

    mprog = obj->pIndexData->mudprogs;

    set_char_color( AT_GREEN, ch );

    if ( !str_cmp( arg2, "list" ) )
    {
	cnt = 0;
	if ( !mprog )
	{
	   send_to_char( "That object has no obj programs.\n", ch );
	   return;
	}
	for ( mprg = mprog; mprg; mprg = mprg->next )
	  ch_printf( ch, "%d>%s %s\n%s\n",
	      ++cnt,
	      mprog_type_to_name( mprg->type ),
	      mprg->arglist,
	      mprg->comlist );
	return;
    }

    if ( !str_cmp( arg2, "edit" ) )
    {
	if ( !mprog )
	{
	   send_to_char( "That object has no obj programs.\n", ch );
	   return;
	}
	argstr = one_argument( argstr, arg4 );
	if ( !arg4.empty() )
	{
	  mptype = get_mpflag( arg4 );    
	  if ( mptype == -1 )
	  {
	    send_to_char( "Unknown program type.\n", ch );
	    return;
	  }
	}
	else
	  mptype = -1;
	if ( value < 1 )
	{
	   send_to_char( "Program not found.\n", ch );
	   return;
	}
	cnt = 0;
	for ( mprg = mprog; mprg; mprg = mprg->next )
	{
	   if ( ++cnt == value )
	   {
		mpedit( ch, mprg, mptype, argstr );
		obj->pIndexData->progtypes = 0;
		for ( mprg = mprog; mprg; mprg = mprg->next )
		   obj->pIndexData->progtypes |= mprg->type;
		return;
	   }
	}
	send_to_char( "Program not found.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "delete" ) )
    {
	int num;
	bool found;

	if ( !mprog )
	{
	   send_to_char( "That object has no obj programs.\n", ch );
	   return;
	}
	argstr = one_argument( argstr, arg4 );
	if ( value < 1 )
	{
	   send_to_char( "Program not found.\n", ch );
	   return;
	}
	cnt = 0; found = FALSE;
	for ( mprg = mprog; mprg; mprg = mprg->next )
	{
	   if ( ++cnt == value )
	   {
		mptype = mprg->type;
		found = TRUE;
		break;
	   }
	}
	if ( !found )
	{
	   send_to_char( "Program not found.\n", ch );
	   return;
	}
	cnt = num = 0;
	for ( mprg = mprog; mprg; mprg = mprg->next )
	   if ( IS_SET( mprg->type, mptype ) )
	     num++;
	if ( value == 1 )
	{
	   mprg_next = obj->pIndexData->mudprogs;
	   obj->pIndexData->mudprogs = mprg_next->next;
	}
	else
	for ( mprg = mprog; mprg; mprg = mprg_next )
	{
	   mprg_next = mprg->next;
	   if ( ++cnt == (value - 1) )
	   {
		mprg->next = mprg_next->next;
		break;
	   }
	}
	invalidate_mprog_editors( mprg_next );
	STRFREE( mprg_next->arglist );
	STRFREE( mprg_next->comlist );
	DISPOSE( mprg_next );
	if ( num <= 1 )
	  REMOVE_BIT( obj->pIndexData->progtypes, mptype );
	send_to_char( "Program removed.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "insert" ) )
    {
	if ( !mprog )
	{
	   send_to_char( "That object has no obj programs.\n", ch );
	   return;
	}
	argstr = one_argument( argstr, arg4 );
	mptype = get_mpflag( arg4 );
	if ( mptype == -1 )
	{
	    send_to_char( "Unknown program type.\n", ch );
	    return;
	}
	if ( value < 1 )
	{
	   send_to_char( "Program not found.\n", ch );
	   return;
	}
	if ( value == 1 )
	{
	   CREATE( mprg, MPROG_DATA, 1 );
	   obj->pIndexData->progtypes	|= static_cast<int>( 1U << mptype );
	   mpedit( ch, mprg, mptype, argstr );
	   mprg->next = mprog;
	   obj->pIndexData->mudprogs = mprg;
	   return;
	}
	cnt = 1;
	for ( mprg = mprog; mprg; mprg = mprg->next )
	{
	   if ( ++cnt == value && mprg->next )
	   {
		CREATE( mprg_next, MPROG_DATA, 1 );
		obj->pIndexData->progtypes |= static_cast<int>( 1U << mptype );
		mpedit( ch, mprg_next, mptype, argstr );
		mprg_next->next = mprg->next;
		mprg->next	= mprg_next;
		return;
	   }
	}
	send_to_char( "Program not found.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "add" ) )
    {
	mptype = get_mpflag( arg3 );
	if ( mptype < 0 || mptype >= 32 )
	{
	   send_to_char( "Unknown program type.\n", ch );
	   return;
	}
	if ( mprog != NULL )
	for ( ; mprog->next; mprog = mprog->next );
	CREATE( mprg, MPROG_DATA, 1 );
	if ( mprog )
	  mprog->next			 = mprg;
	else
	  obj->pIndexData->mudprogs	 = mprg;
	obj->pIndexData->progtypes	|= static_cast<int>( 1U << mptype );
	mpedit( ch, mprg, mptype, argstr );
	mprg->next = NULL;
	return;
    }

    {
	char empty[] = "";
	do_opedit( ch, empty );
    }
}



/*
 * RoomProg Support
 */
void rpedit( CHAR_DATA *ch, MPROG_DATA *mprg, int mptype, std::string& argument )
{
	if ( mptype >= 0 && mptype < 32 )
	{
	  mprg->type = static_cast<int>( 1U << mptype );
	  if ( mprg->arglist )
	    STRFREE( mprg->arglist );
	  mprg->arglist = STRALLOC( argument );
	}
	ch->substate = SUB_MPROG_EDIT;
	ch->dest_buf = mprg;
	if(!mprg->comlist)
          mprg->comlist = STRALLOC("");
	start_editing( ch, mprg->comlist );
	return;
}

void do_rpedit( CHAR_DATA *ch, char *argument )
{
    std::string arg1;
    std::string arg2;
    std::string arg3;
	std::string argstr = argument;
    MPROG_DATA *mprog, *mprg, *mprg_next;
    int value, mptype, cnt;

    if ( IS_NPC( ch ) )
    {
	send_to_char( "Mob's can't rpedit\n", ch );
	return;    
    }

    if ( !ch->desc || ch->desc->closing || ch->desc->write_failed )
    {
	send_to_char( "You have no descriptor\n", ch );
	return;
    }

    switch( ch->substate )
    {
	default:
	  break;
	case SUB_RESTRICTED:
		send_to_char( "You can't use this command from within another command.\n", ch );
		return;	  
	case SUB_MPROG_EDIT:
	  if ( !ch->dest_buf )
	  {
		send_to_char( "Fatal error: report to Thoric.\n", ch );
		bug( "do_rpedit: sub_rprog_edit: NULL ch->dest_buf" );
		ch->substate = SUB_NONE;
		return;
	  }
	  mprog	 = (MPROG_DATA *) ch->dest_buf;
	  if ( mprog->comlist )
	    STRFREE( mprog->comlist );
	  mprog->comlist = copy_buffer( ch );
	  stop_editing( ch );
	  return;
    }

    smash_tilde( argstr );
    argstr = one_argument( argstr, arg1 );
    argstr = one_argument( argstr, arg2 );
    value = strtoi( arg2 );
    /* argstr = one_argument( argstr, arg3 ); */

    if ( arg1.empty() )
    {
	send_to_char( "Syntax: rpedit <command> [number] <program> <value>\n", ch );
	send_to_char( "\n",						ch );
	send_to_char( "Command being one of:\n",			ch );
	send_to_char( "  add delete insert edit list\n",		ch );
	send_to_char( "Program being one of:\n",			ch );
	send_to_char( "  act speech rand sleep rest rfight entry\n",  ch );
	send_to_char( "  leave death\n",                              ch );
	send_to_char( "\n",						ch );
	send_to_char( "You should be standing in room you wish to edit.\n",ch);
	return;
    }

    if ( !can_rmodify( ch, ch->in_room ) )
	return;

    mprog = ch->in_room->mudprogs;

    set_char_color( AT_GREEN, ch );

    if ( !str_cmp( arg1, "list" ) )
    {
	cnt = 0;
	if ( !mprog )
	{
	   send_to_char( "This room has no room programs.\n", ch );
	   return;
	}
	for ( mprg = mprog; mprg; mprg = mprg->next )
	  ch_printf( ch, "%d>%s %s\n%s\n",
	      ++cnt,
	      mprog_type_to_name( mprg->type ),
	      mprg->arglist,
	      mprg->comlist );
	return;
    }

    if ( !str_cmp( arg1, "edit" ) )
    {
	if ( !mprog )
	{
	   send_to_char( "This room has no room programs.\n", ch );
	   return;
	}
	argstr = one_argument( argstr, arg3 );
	if ( arg3[0] != '\0' )
	{
	  mptype = get_mpflag( arg3 );    
	  if ( mptype == -1 )
	  {
	    send_to_char( "Unknown program type.\n", ch );
	    return;
	  }
	}
	else
	  mptype = -1;
	if ( value < 1 )
	{
	   send_to_char( "Program not found.\n", ch );
	   return;
	}
	cnt = 0;
	for ( mprg = mprog; mprg; mprg = mprg->next )
	{
	   if ( ++cnt == value )
	   {
		mpedit( ch, mprg, mptype, argstr );
		ch->in_room->progtypes = 0;
		for ( mprg = mprog; mprg; mprg = mprg->next )
		   ch->in_room->progtypes |= mprg->type;
		return;
	   }
	}
	send_to_char( "Program not found.\n", ch );
	return;
    }

    if ( !str_cmp( arg1, "delete" ) )
    {
	int num;
	bool found;

	if ( !mprog )
	{
	   send_to_char( "That room has no room programs.\n", ch );
	   return;
	}
	argstr = one_argument( argstr, arg3 );
	if ( value < 1 )
	{
	   send_to_char( "Program not found.\n", ch );
	   return;
	}
	cnt = 0; found = FALSE;
	for ( mprg = mprog; mprg; mprg = mprg->next )
	{
	   if ( ++cnt == value )
	   {
		mptype = mprg->type;
		found = TRUE;
		break;
	   }
	}
	if ( !found )
	{
	   send_to_char( "Program not found.\n", ch );
	   return;
	}
	cnt = num = 0;
	for ( mprg = mprog; mprg; mprg = mprg->next )
	   if ( IS_SET( mprg->type, mptype ) )
	     num++;
	if ( value == 1 )
	{
	   mprg_next = ch->in_room->mudprogs;
	   ch->in_room->mudprogs = mprg_next->next;
	}
	else
	for ( mprg = mprog; mprg; mprg = mprg_next )
	{
	   mprg_next = mprg->next;
	   if ( ++cnt == (value - 1) )
	   {
		mprg->next = mprg_next->next;
		break;
	   }
	}
	invalidate_mprog_editors( mprg_next );
	STRFREE( mprg_next->arglist );
	STRFREE( mprg_next->comlist );
	DISPOSE( mprg_next );
	if ( num <= 1 )
	  REMOVE_BIT( ch->in_room->progtypes, mptype );
	send_to_char( "Program removed.\n", ch );
	return;
    }

    if ( !str_cmp( arg1, "insert" ) )
    {
	if ( !mprog )
	{
	   send_to_char( "That room has no room programs.\n", ch );
	   return;
	}
	argstr = one_argument( argstr, arg3 );
	mptype = get_mpflag( arg3 );
	if ( mptype == -1 )
	{
	   send_to_char( "Unknown program type.\n", ch );
	   return;
	}
	if ( value < 1 )
	{
	   send_to_char( "Program not found.\n", ch );
	   return;
	}
	if ( value == 1 )
	{
	   CREATE( mprg, MPROG_DATA, 1 );
	   ch->in_room->progtypes |= static_cast<int>( 1U << mptype );
	   rpedit( ch, mprg, mptype, argstr );
	   mprg->next = mprog;
	   ch->in_room->mudprogs = mprg;
	   return;
	}
	cnt = 1;
	for ( mprg = mprog; mprg; mprg = mprg->next )
	{
	   if ( ++cnt == value && mprg->next )
	   {
		CREATE( mprg_next, MPROG_DATA, 1 );
		ch->in_room->progtypes |= static_cast<int>( 1U << mptype );
		rpedit( ch, mprg_next, mptype, argstr );
		mprg_next->next = mprg->next;
		mprg->next	= mprg_next;
		return;
	   }
	}
	send_to_char( "Program not found.\n", ch );
	return;
    }

    if ( !str_cmp( arg1, "add" ) )
    {
	mptype = get_mpflag( arg2 );
	if ( mptype < 0 || mptype >= 32 )
	{
	   send_to_char( "Unknown program type.\n", ch );
	   return;
	}
	if ( mprog )
	  for ( ; mprog->next; mprog = mprog->next );
	CREATE( mprg, MPROG_DATA, 1 );
	if ( mprog )
	  mprog->next		= mprg;
	else
	  ch->in_room->mudprogs	= mprg;
	ch->in_room->progtypes |= static_cast<int>( 1U << mptype );
	rpedit( ch, mprg, mptype, argstr );
	mprg->next = NULL;
	return;
    }

    {
	char empty[] = "";
	do_rpedit( ch, empty );
    }
}

void do_rdelete( CHAR_DATA *ch, char *argument )
{
    std::string arg;
    ROOM_INDEX_DATA *location;

    one_argument( argument, arg );

    /* Temporarily disable this command. */
    //return;

    if ( arg.empty() )
    {
	send_to_char( "Delete which room?\n", ch );
	return;
    }

    /* Find the room. */
    if ( ( location = find_location( ch, arg ) ) == NULL )
    {
	send_to_char( "No such location.\n", ch );
	return;
    }

    /* Does the player have the right to delete this room? */
    if ( get_trust( ch ) < ch->game->get_sysdata()->level_modify_proto
    && ( location->vnum < ch->pcdata->r_range_lo || 
         location->vnum > ch->pcdata->r_range_hi ) )
    {
      send_to_char( "That room is not in your assigned range.\n", ch );
      return;
    }

    if ( location->ship || ship_from_cockpit(ch->game, location->vnum) )
    {
        send_to_char( "Remove the room from the ship before deleting it.\n", ch );
        return;
    }

    /* We could go to the trouble of clearing out the room, but why? */
    if ( location->first_person || location->first_content )
    {
      send_to_char( "The room must be empty first.\n", ch );
      return;
    }

    /* Ok, we've determined that the room exists, it is empty and the 
       player has the authority to delete it, so let's dump the thing. 
       The function to do it is in db.c so it can access the top-room 
       variable. */
    if ( !delete_room( location ) )
    {
        send_to_char( "Unable to delete that room.\n", ch );
        return;
    }

    send_to_char( "Room deleted.\n", ch );
    return;
}
/* Is valid vnum checks to make sure an area has the valid vnum for any type
   types: 0=room, 1=obj, 2=mob                     -->Keberus 12/03/08 -DV added 3-14-26  */
bool is_valid_vnum( int vnum, short type )
{
   AREA_DATA *area;
   int low_value =-1, hi_value =-1;
   bool isValid = FALSE;

   if( (type < VCHECK_ROOM) || (type > VCHECK_MOB) )
   {
       bug( "is_valid_vnum: bad type %d", type );
       return FALSE;
   }
   for( area = first_area; area; area = area->next )
   {
        if( type == VCHECK_ROOM )
        {
            low_value = area->low_r_vnum;
            hi_value = area->hi_r_vnum;
        }
        else if( type == VCHECK_OBJ )
        {
            low_value = area->low_o_vnum;
            hi_value = area->hi_o_vnum;
        }
        else
        {
            low_value = area->low_m_vnum;
            hi_value = area->hi_m_vnum;
        }

        if( (vnum >= low_value) && (vnum <= hi_value ) )
        {
            isValid = TRUE;
            break;
        }
   }
   for( area = first_build; area; area = area->next )
   {
      if( type == VCHECK_ROOM )
      {
         low_value = area->low_r_vnum;
         hi_value = area->hi_r_vnum;
      }
      else if( type == VCHECK_OBJ )
      {
         low_value = area->low_o_vnum;
         hi_value = area->hi_o_vnum;
      }
      else
      {
         low_value = area->low_m_vnum;
         hi_value = area->hi_m_vnum;
      }

      if( ( vnum >= low_value ) && ( vnum <= hi_value ) )
      {
         isValid = TRUE;
         break;
      }
   }
   return isValid;
}

/* Lists all exits that links the specified area with others.
 * Idea for it after a talk with Iliana - Luc 11/2000
 * Modified to include a "reverse" option similar to Smaug 1.8, plus provided
 * a colorized version.  Slightly reworked the logic too. - Luc 06/2007
 */
void do_alinks( CHAR_DATA* ch,  char* argument )
{
   static const char *dirs[] = { "n", "e", "s", "w", "u", "d", "ne", "nw", "se", "sw", "--" };
   std::string buf;
   std::string argstr = argument;
   AREA_DATA *area;
   AREA_DATA *target;
   ROOM_INDEX_DATA *room;
   EXIT_DATA *rexit;
   FLAG_SET fmask;
   FLAG_SET dummy;
   int rnum, dnum, count, detail;
   bool rev = FALSE;
   bool ex_found;
   bool rm_found;

   argstr = one_argument( argstr, buf );
   if( buf.empty() )
   {
      send_to_char( "&wPlease see the related helpfile.\r\n", ch );
      return;
   }

   for( area = first_area, target = NULL; area; area = area->next )
   {
      if( IS_SET( area->status, AREA_DELETED ) )
         continue;
      if( !str_cmp( area->filename, buf ) )
      {
         target = area;
         break;
      }
   }

   if( !target )
   {
      send_to_char( "&wNo areas found with the supplied name.\r\n", ch );
      return;
   }

   count = detail = 0;
   if( !argstr.empty() )
   {
      if( !str_prefix( argstr, "detailed" ) )
         detail = 1;
      else if( !str_prefix( argstr, "names" ) )
         detail = 2;
      else if( !str_prefix( argstr, "reverse" ) )
         rev = TRUE, detail = 1;
   }
   ch_printf( ch, "&wListing all links from &W%s &wto &W%s&w...\r\n\r\n",
              rev ? "&wthe world" : (target->name ? target->name : "(unnamed)"),
              rev ? (target->name ? target->name : "(unnamed)") : "&wthe world" );

   fmask.reset();
   BV_SET_BIT( fmask, ROOM_NO_MOB );
   BV_SET_BIT( fmask, ROOM_PRIVATE );
   BV_SET_BIT( fmask, ROOM_SOLITARY );
   BV_SET_BIT( fmask, ROOM_NOFLOOR );
   BV_SET_BIT( fmask, ROOM_PROTOTYPE );

   for( area = first_area; area; area = area->next )
   {
      if( IS_SET( area->status, AREA_DELETED ) )
         continue;
      if( rev ? area == target : area != target )
         continue;
      rm_found = FALSE;
      for( rnum = area->low_r_vnum; rnum <= area->hi_r_vnum; rnum++ )
      {
         room = get_room_index( rnum );
         if( !room )
            continue;
         ex_found = FALSE;
         for( rexit = room->first_exit; rexit; rexit = rexit->next )
         {
            if( !rexit->to_room || !rexit->to_room->area )
               continue;
            if( rev ? rexit->to_room->area == target : rexit->to_room->area != target )
            {
               /*
                * exit is an inter-area link involving the target area 
                */
               count++;
               if( !ex_found )
               {
                  /*
                   * print room's data only once, the same with area names 
                   */
                  if( !rm_found && rev )
                     ch_printf( ch, "&W%s &c- &W%s\r\n\r\n",
                                area->filename ? area->filename : "(unknown)",
                                area->name ? area->name : "(unnamed)" );
                  ch_printf( ch, "  &G%d &c- &w%s", room->vnum, room->name ? room->name : "(unnamed)" );
                  {
                     dummy.reset();
                     size_t max_bits = std::min(fmask.size(), room->room_flags.size());
                     for( size_t i = 0; i < max_bits; i++ )
                        if (fmask.test(i) && room->room_flags.test(i))
                           dummy.set(i);
                     ch_printf( ch, " &c- &O%s", bitset_to_string( dummy, r_flags ).c_str() );
                  }
                  send_to_char( "\r\n", ch );
               }
               dnum = URANGE( 0, rexit->vdir, 10 );
               if( detail == 0 )
                  ch_printf( ch, "%s&C%s:&g%d&O%s%s%s", ex_found ? " " : "    ", dirs[dnum], rexit->vnum,
                             "", rexit->key <= 0 ? "" : "k",
                             rexit->exit_info ? "f" : "" );
               else if( detail == 1 )
               {
                  ch_printf( ch, "    &C%-2s&c:&g%d&O%s &c- %s%s", dirs[dnum], rexit->vnum,
                             "", rev ? "&w" : "&W",
                             rev ? (rexit->to_room->name ? rexit->to_room->name : "(unnamed)")
                                 : (rexit->to_room->area->name ? rexit->to_room->area->name : "(no area)") );
                  if( rexit->exit_info )
                     ch_printf( ch, " &c- &O%s", flag_string( rexit->exit_info, (char* const*)(ex_flags) ) );
                  if( rexit->key > 0 )
                     ch_printf( ch, " &ckey:&W%d", rexit->key );
                  send_to_char( "\r\n", ch );
               }
               else
                  ch_printf( ch, "    &C%-2s&c:&g%d&O%s%s%s &c- &W%s &c- &w%s\r\n", dirs[dnum], rexit->vnum,
                             "", rexit->key <= 0 ? "" : "k",
                             rexit->exit_info ? "f" : "",
                             rexit->to_room->area->name ? rexit->to_room->area->name : "(no area)",
                             rexit->to_room->name ? rexit->to_room->name : "(unnamed)" );
               ex_found = TRUE;
            }
         }

         if( ex_found )
         {
            if( detail == 0 )
               send_to_char( "\r\n", ch );
            rm_found = TRUE;
         }
      }
      if( rm_found )
         send_to_char( "\r\n", ch );
   }
   if( count )
      ch_printf( ch, "&wFound &C%d&w link(s).\r\n", count );
   else
      send_to_char( "&wNo links exists.\r\n", ch );
}
