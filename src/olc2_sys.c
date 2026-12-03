/***************************************************************************
*                                 SWRIP                                    *
*--------------------------------------------------------------------------*
* SWRIP Code Additions and changes from the SWR Code                       *
* copyright (c) 2004+ by Mark Miller / Darrik Vequir                       *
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
*       OLC2 System & Admin Editors (Clan, Skill, Command, Help)           *
****************************************************************************/

#include <algorithm>
#include <cctype>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>
#include "mud.h"
#include "olc.h"

extern char *help_greeting;
extern int get_risflag(const std::string &flag);

namespace
{

std::string trim_copy(std::string s)
{
    size_t first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return "";
    size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

bool parse_strict_long(const std::string &s, long &out)
{
    if (s.empty())
        return false;

    char *end = nullptr;
    long val = strtol(s.c_str(), &end, 10);
    if (!end || *end != '\0')
        return false;

    out = val;
    return true;
}

bool is_valid_realm_filename(const std::string &name)
{
    if (name.empty() || name.size() > 230)
        return false;
    if (!isalnum(static_cast<unsigned char>(name.front())))
        return false;
    if (name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-") != std::string::npos)
        return false;
    if (name.find("..") != std::string::npos)
        return false;
    return true;
}

const char *const olc_clan_type_names[] =
{
    "plain",
    "crime",
    "guild",
    "subclan",
    nullptr
};

const char *const olc_position_names[] =
{
    "dead",
    "mortal",
    "incap",
    "stunned",
    "sleeping",
    "resting",
    "sitting",
    "fighting",
    "standing",
    "mounted",
    "shove",
    "drag",
    nullptr
};

const char *const olc_log_names[] =
{
    "normal",
    "always",
    "never",
    "build",
    "high",
    "comm",
    "all",
    nullptr
};

const char *const olc_skill_target_names[] =
{
    "ignore",
    "offensive",
    "defensive",
    "self",
    "objinv",
    "semioffensive",
    nullptr
};

const char *const olc_skill_saves_names[] =
{
    "none",
    "poison_death",
    "wands",
    "para_petri",
    "breath",
    "spell_staff",
    nullptr
};

const char *const olc_skill_damage_names[] =
{
    "none",
    "fire",
    "cold",
    "electricity",
    "energy",
    "acid",
    "poison",
    "drain",
    nullptr
};

const char *const olc_skill_action_names[] =
{
    "none",
    "create",
    "destroy",
    "resist",
    "suscept",
    "divinate",
    "obscure",
    "change",
    nullptr
};

const char *const olc_skill_class_names[] =
{
    "none",
    "lunar",
    "solar",
    "travel",
    "summon",
    "life",
    "death",
    "illusion",
    nullptr
};

const char *const olc_skill_power_names[] =
{
    "none",
    "minor",
    "greater",
    "major",
    nullptr
};

const char *const olc_skill_flag_names[] =
{
    "water",
    "earth",
    "air",
    "astral",
    "area",
    "distant",
    "reverse",
    "save_half_dam",
    "save_negates",
    "accumulative",
    "recastable",
    "noscribe",
    "nobrew",
    "group",
    "object",
    "character",
    "secretskill",
    "pksensitive",
    "stoponfail",
    nullptr
};

int lookup_legacy_or_int(const std::string &value, const char *const *table, int min_v, int max_v)
{
    int idx = 0;
    if (enum_from_string_legacy(value, idx, table) && idx >= min_v && idx <= max_v)
        return idx;

    int num = 0;
    if (olc_format_parse_strict_int(value, num) && num >= min_v && num <= max_v)
        return num;

    return -1;
}

unsigned int skill_packed_bits(const SKILLTYPE *skill, int shift, unsigned int mask)
{
    if (!skill)
        return 0;
    return (static_cast<unsigned int>(skill->flags) >> shift) & mask;
}

void set_skill_packed_bits(SKILLTYPE *skill, int shift, unsigned int mask, unsigned int val)
{
    if (!skill)
        return;
    unsigned int u = static_cast<unsigned int>(skill->flags);
    u = (u & ~(mask << shift)) | ((val & mask) << shift);
    skill->flags = static_cast<int>(u);
}

std::string skill_flags_to_string(const SKILLTYPE *skill)
{
    if (!skill)
        return "none";

    std::string out;
    const unsigned int u = static_cast<unsigned int>(skill->flags);
    for (int i = 0; olc_skill_flag_names[i] != nullptr; ++i)
    {
        if ((u & (1U << (i + 11))) != 0)
        {
            if (!out.empty())
                out += " ";
            out += olc_skill_flag_names[i];
        }
    }
    return out.empty() ? "none" : out;
}

bool apply_skill_flags_string(SKILLTYPE *skill, const std::string &value)
{
    if (!skill)
        return false;

    std::istringstream iss(value);
    std::string token;
    unsigned int next_u = static_cast<unsigned int>(skill->flags);
    bool changed = false;

    while (iss >> token)
    {
        if (token.empty())
            continue;

        if (!str_cmp(token, "none") || !str_cmp(token, "clear"))
        {
            for (int i = 0; olc_skill_flag_names[i] != nullptr; ++i)
                next_u &= ~(1U << (i + 11));
            changed = true;
            continue;
        }

        char op = 0;
        if (token[0] == '+' || token[0] == '-' || token[0] == '!')
        {
            op = token[0];
            token.erase(0, 1);
        }

        if (token.empty())
            return false;

        int idx = -1;
        for (int i = 0; olc_skill_flag_names[i] != nullptr; ++i)
        {
            if (!str_cmp(token, olc_skill_flag_names[i]))
            {
                idx = i;
                break;
            }
        }
        if (idx < 0)
            return false;

        const unsigned int bit = 1U << (idx + 11);
        switch (op)
        {
            case '-':
                next_u &= ~bit;
                break;
            case '!':
                next_u ^= bit;
                break;
            case '+':
            default:
                next_u |= bit;
                break;
        }
        changed = true;
    }

    if (!changed)
        return false;

    skill->flags = static_cast<int>(next_u);
    return true;
}

SMAUG_AFF *clone_smaug_affects(const SMAUG_AFF *src)
{
    SMAUG_AFF *first = nullptr;
    SMAUG_AFF *last = nullptr;

    for (; src; src = src->next)
    {
        SMAUG_AFF *af = nullptr;
        CREATE(af, SMAUG_AFF, 1);
        af->duration = str_dup(src->duration ? src->duration : "");
        af->location = src->location;
        af->modifier = str_dup(src->modifier ? src->modifier : "");
        af->bitvector = src->bitvector;
        af->next = nullptr;

        if (!first)
            first = af;
        else
            last->next = af;
        last = af;
    }

    return first;
}

void free_smaug_affects(SMAUG_AFF *af)
{
    while (af)
    {
        SMAUG_AFF *next = af->next;
        if (af->duration)
            STR_DISPOSE(af->duration);
        if (af->modifier)
            STR_DISPOSE(af->modifier);
        DISPOSE(af);
        af = next;
    }
}

std::string skill_affect_summary(SKILLTYPE *skill)
{
    if (!skill || !skill->affects)
        return "none";

    std::string out;
    int idx = 1;
    for (const SMAUG_AFF *af = skill->affects; af; af = af->next, ++idx)
    {
        if (!out.empty())
            out += "; ";
        int base_loc = af->location % REVERSE_APPLY;
        std::string loc_name = get_flag_name(a_types, base_loc, MAX_APPLY_TYPE);
        if (af->location >= REVERSE_APPLY)
            loc_name = "!" + loc_name;
        out += "#" + std::to_string(idx) + " " + loc_name
            + " mod=" + (af->modifier && af->modifier[0] ? af->modifier : "0")
            + " dur=" + (af->duration && af->duration[0] ? af->duration : "0");
    }
    return out;
}

void show_skill_affect_help(CHAR_DATA *ch)
{
    send_to_char("Usage:\n", ch);
    send_to_char("  affect add <location> <modifier> [duration] [bitvector]\n", ch);
    send_to_char("  affect delete <#>\n", ch);
}

bool olc_skill_edit_affect_field(CHAR_DATA *ch, SKILLTYPE *skill)
{
    if (!ch || !ch->desc || !ch->desc->olc || !skill)
        return false;

    std::string arg = trim_copy(ch->desc->olc->last_cmd_arg);
    if (arg.empty())
    {
        show_skill_affect_help(ch);
        return false;
    }

    std::string sub;
    arg = one_argument(arg, sub);

    if (!str_cmp(sub, "delete") || !str_cmp(sub, "remove"))
    {
        int num = 0;
        if (!olc_format_parse_strict_int(trim_copy(arg), num) || num <= 0)
        {
            send_to_char("Syntax: affect delete <#>\n", ch);
            return false;
        }

        SMAUG_AFF *prev = nullptr;
        SMAUG_AFF *cur = skill->affects;
        int cnt = 1;
        while (cur && cnt < num)
        {
            prev = cur;
            cur = cur->next;
            ++cnt;
        }
        if (!cur)
        {
            send_to_char("No such skill affect.\n", ch);
            return false;
        }

        if (prev)
            prev->next = cur->next;
        else
            skill->affects = cur->next;

        if (cur->duration)
            STR_DISPOSE(cur->duration);
        if (cur->modifier)
            STR_DISPOSE(cur->modifier);
        DISPOSE(cur);

        ch->desc->olc->dirty = true;
        send_to_char("Skill affect removed.\n", ch);
        return true;
    }

    if (!str_cmp(sub, "add"))
    {
        std::string location;
        std::string modifier;
        std::string duration;
        std::string bv_word;

        arg = one_argument(arg, location);
        arg = one_argument(arg, modifier);
        arg = one_argument(arg, duration);

        if (location.empty() || modifier.empty())
        {
            show_skill_affect_help(ch);
            return false;
        }

        int loc = (location[0] == '!')
            ? (get_atype(location.substr(1)) + REVERSE_APPLY)
            : get_atype(location);
        if (loc < 0 || (loc % REVERSE_APPLY) < 0 || (loc % REVERSE_APPLY) >= MAX_APPLY_TYPE)
        {
            send_to_char("Unknown affect location.\n", ch);
            return false;
        }

        int bit = 0;
        while (!arg.empty())
        {
            arg = one_argument(arg, bv_word);
            int tmpbit = get_aflag(bv_word);
            if (tmpbit < 0)
            {
                ch_printf(ch, "Unknown bitvector: %s\n", bv_word.c_str());
                return false;
            }
            bit = tmpbit;
        }

        if (!str_cmp(duration, "0"))
            duration.clear();
        if (!str_cmp(modifier, "0"))
            modifier.clear();

        int base_loc = loc % REVERSE_APPLY;
        if (base_loc == APPLY_AFFECT)
        {
            int modval = get_aflag(modifier);
            if (modval < 0)
                modval = 0;
            modifier = std::to_string(modval);
        }
        else if (base_loc == APPLY_RESISTANT || base_loc == APPLY_IMMUNE || base_loc == APPLY_SUSCEPTIBLE)
        {
            int modval = get_risflag(modifier);
            if (modval < 0)
                modval = 0;
            modifier = std::to_string(modval);
        }

        SMAUG_AFF *af = nullptr;
        CREATE(af, SMAUG_AFF, 1);
        af->duration = str_dup(duration);
        af->location = loc;
        af->modifier = str_dup(modifier);
        af->bitvector = bit;
        af->next = skill->affects;
        skill->affects = af;

        ch->desc->olc->dirty = true;
        send_to_char("Skill affect added.\n", ch);
        return true;
    }

    show_skill_affect_help(ch);
    return false;
}

CLAN_DATA *find_clan_in_ctx(GameContext *ctx, const std::string &name)
{
    if (!ctx || name.empty())
        return nullptr;

    for (CLAN_DATA *clan = ctx->first_clan; clan; clan = clan->next)
    {
        if (clan->name && !str_cmp(name, clan->name))
            return clan;
    }
    return nullptr;
}

SKILLTYPE *find_skill_in_ctx(GameContext *ctx, const std::string &arg, int *out_sn = nullptr)
{
    if (!ctx || arg.empty())
        return nullptr;

    if (is_number(arg))
    {
        int sn = strtoi(arg);
        if (sn >= 0 && sn < ctx->top_sn && ctx->skill_table[sn] && ctx->skill_table[sn]->name)
        {
            if (out_sn)
                *out_sn = sn;
            return ctx->skill_table[sn];
        }
        return nullptr;
    }

    for (int sn = 0; sn < ctx->top_sn; ++sn)
    {
        SKILLTYPE *sk = ctx->skill_table[sn];
        if (sk && sk->name && !str_cmp(arg, sk->name))
        {
            if (out_sn)
                *out_sn = sn;
            return sk;
        }
    }

    for (int sn = 0; sn < ctx->top_sn; ++sn)
    {
        SKILLTYPE *sk = ctx->skill_table[sn];
        if (sk && sk->name && !str_prefix(arg, sk->name))
        {
            if (out_sn)
                *out_sn = sn;
            return sk;
        }
    }

    return nullptr;
}

CMDTYPE *find_command_in_ctx(GameContext *ctx, const std::string &name)
{
    if (!ctx || name.empty())
        return nullptr;

    const size_t bucket = command_hash_bucket(static_cast<unsigned char>(name.front()));
    for (CMDTYPE *cmd = ctx->command_hash[bucket]; cmd; cmd = cmd->next)
    {
        if (cmd->name && !str_cmp(name, cmd->name))
            return cmd;
    }
    for (CMDTYPE *cmd = ctx->command_hash[bucket]; cmd; cmd = cmd->next)
    {
        if (cmd->name && !str_prefix(name, cmd->name))
            return cmd;
    }
    return nullptr;
}

bool command_name_exists_in_ctx(GameContext *ctx, const std::string &name, const void *ignore_ptr)
{
    if (!ctx || name.empty())
        return false;

    const size_t bucket = command_hash_bucket(static_cast<unsigned char>(name.front()));
    for (CMDTYPE *cmd = ctx->command_hash[bucket]; cmd; cmd = cmd->next)
    {
        if (cmd == ignore_ptr)
            continue;
        if (cmd->name && !str_cmp(name, cmd->name))
            return true;
    }
    return false;
}

void unlink_command_in_ctx(GameContext *ctx, CMDTYPE *cmd)
{
    if (!ctx || !cmd)
        return;

    for (size_t b = 0; b < COMMAND_HASH_BUCKETS; ++b)
    {
        if (ctx->command_hash[b] == cmd)
        {
            ctx->command_hash[b] = cmd->next;
            cmd->next = nullptr;
            return;
        }
        for (CMDTYPE *prev = ctx->command_hash[b]; prev; prev = prev->next)
        {
            if (prev->next == cmd)
            {
                prev->next = cmd->next;
                cmd->next = nullptr;
                return;
            }
        }
    }
}

void add_command_in_ctx(GameContext *ctx, CMDTYPE *cmd)
{
    if (!ctx || !cmd || !cmd->name || cmd->name[0] == '\0' || !cmd->do_fun)
        return;

    for (int x = 0; cmd->name[x] != '\0'; ++x)
        cmd->name[x] = LOWER(cmd->name[x]);

    const size_t bucket = command_hash_bucket(static_cast<unsigned char>(cmd->name[0]));
    cmd->next = nullptr;
    if (!ctx->command_hash[bucket])
    {
        ctx->command_hash[bucket] = cmd;
        return;
    }

    CMDTYPE *tail = ctx->command_hash[bucket];
    while (tail->next)
        tail = tail->next;
    tail->next = cmd;
}

void olc_clan_edit_help(CHAR_DATA *ch)
{
    send_to_char("CLEDIT commands:\n", ch);
    send_to_char("  show [field]\n", ch);
    send_to_char("  help/? [field]\n", ch);
    send_to_char("  commit\n", ch);
    send_to_char("  revert\n", ch);
    send_to_char("  stop save | stop abort (or save/abort)\n", ch);
    send_to_char("  <field> <value>\n", ch);
}

void olc_skill_edit_help(CHAR_DATA *ch)
{
    send_to_char("SKEDIT commands:\n", ch);
    send_to_char("  show [field]\n", ch);
    send_to_char("  help/? [field]\n", ch);
    send_to_char("  commit\n", ch);
    send_to_char("  revert\n", ch);
    send_to_char("  stop save | stop abort (or save/abort)\n", ch);
    send_to_char("  <field> <value>\n", ch);
}

void olc_command_edit_help(CHAR_DATA *ch)
{
    send_to_char("CMDEDIT commands:\n", ch);
    send_to_char("  show [field]\n", ch);
    send_to_char("  help/? [field]\n", ch);
    send_to_char("  commit\n", ch);
    send_to_char("  revert\n", ch);
    send_to_char("  stop save | stop abort (or save/abort)\n", ch);
    send_to_char("  <field> <value>\n", ch);
}

void olc_help_edit_help(CHAR_DATA *ch)
{
    send_to_char("HLPEDIT commands:\n", ch);
    send_to_char("  show [field]\n", ch);
    send_to_char("  help/? [field]\n", ch);
    send_to_char("  commit\n", ch);
    send_to_char("  revert\n", ch);
    send_to_char("  stop save | stop abort (or save/abort)\n", ch);
    send_to_char("  <field> <value>\n", ch);
}

// ---------------------------------------------------------------------------
// CLAN OlcOps
// ---------------------------------------------------------------------------

void *clan_olc_clone(const void *src_ptr)
{
    const CLAN_DATA *src = static_cast<const CLAN_DATA *>(src_ptr);
    if (!src)
        return nullptr;

    CLAN_DATA *dst = nullptr;
    CREATE(dst, CLAN_DATA, 1);
    dst->game = src->game;
    dst->mainclan = src->mainclan;
    dst->filename = src->filename ? str_dup(src->filename) : nullptr;
    dst->name = STRALLOC(src->name ? src->name : "");
    dst->description = STRALLOC(src->description ? src->description : "");
    dst->leader = STRALLOC(src->leader ? src->leader : "");
    dst->number1 = STRALLOC(src->number1 ? src->number1 : "");
    dst->number2 = STRALLOC(src->number2 ? src->number2 : "");
    dst->tmpstr = STRALLOC(src->tmpstr ? src->tmpstr : "");

    dst->pkills = src->pkills;
    dst->pdeaths = src->pdeaths;
    dst->mkills = src->mkills;
    dst->mdeaths = src->mdeaths;
    dst->clan_type = src->clan_type;
    dst->members = src->members;
    dst->board = src->board;
    dst->storeroom = src->storeroom;
    dst->guard1 = src->guard1;
    dst->guard2 = src->guard2;
    dst->patrol1 = src->patrol1;
    dst->patrol2 = src->patrol2;
    dst->trooper1 = src->trooper1;
    dst->trooper2 = src->trooper2;
    dst->funds = src->funds;
    dst->spacecraft = src->spacecraft;
    dst->vehicles = src->vehicles;
    dst->jail = src->jail;
    dst->enlistroom1 = src->enlistroom1;
    dst->enlistroom2 = src->enlistroom2;
    return dst;
}

void clan_olc_free_clone(void *obj)
{
    CLAN_DATA *clan = static_cast<CLAN_DATA *>(obj);
    if (!clan)
        return;

    if (clan->filename)
        STR_DISPOSE(clan->filename);
    if (clan->name)
        STRFREE(clan->name);
    if (clan->description)
        STRFREE(clan->description);
    if (clan->leader)
        STRFREE(clan->leader);
    if (clan->number1)
        STRFREE(clan->number1);
    if (clan->number2)
        STRFREE(clan->number2);
    if (clan->tmpstr)
        STRFREE(clan->tmpstr);
    DISPOSE(clan);
}

void clan_olc_apply_changes(void *original, void *working)
{
    CLAN_DATA *dst = static_cast<CLAN_DATA *>(original);
    CLAN_DATA *src = static_cast<CLAN_DATA *>(working);
    if (!dst || !src)
        return;

    if (dst->filename)
        STR_DISPOSE(dst->filename);
    dst->filename = src->filename ? str_dup(src->filename) : nullptr;

    olc_replace_string(dst->name, src->name);
    olc_replace_string(dst->description, src->description);
    olc_replace_string(dst->leader, src->leader);
    olc_replace_string(dst->number1, src->number1);
    olc_replace_string(dst->number2, src->number2);

    if (dst->mainclan && src->clan_type != CLAN_SUBCLAN)
    {
        UNLINK(dst, dst->mainclan->first_subclan, dst->mainclan->last_subclan, next_subclan, prev_subclan);
        dst->mainclan = nullptr;
    }

    dst->pkills = src->pkills;
    dst->pdeaths = src->pdeaths;
    dst->mkills = src->mkills;
    dst->mdeaths = src->mdeaths;
    dst->clan_type = src->clan_type;
    dst->members = src->members;
    dst->board = src->board;
    dst->storeroom = src->storeroom;
    dst->guard1 = src->guard1;
    dst->guard2 = src->guard2;
    dst->patrol1 = src->patrol1;
    dst->patrol2 = src->patrol2;
    dst->trooper1 = src->trooper1;
    dst->trooper2 = src->trooper2;
    dst->funds = src->funds;
    dst->spacecraft = src->spacecraft;
    dst->vehicles = src->vehicles;
    dst->jail = src->jail;
    dst->enlistroom1 = src->enlistroom1;
    dst->enlistroom2 = src->enlistroom2;
}

void clan_olc_save(CHAR_DATA *ch, void *original)
{
    CLAN_DATA *clan = static_cast<CLAN_DATA *>(original);
    if (!clan)
        return;

    if (!clan->filename || clan->filename[0] == '\0')
    {
        if (ch)
            send_to_char("Warning: clan has no filename; clan file not saved.\n", ch);
        return;
    }

    save_clan(clan);
}

bool olc_clan_edit_interpret(CHAR_DATA *ch, const std::string &command, const std::string &argument)
{
    return olc_generic_inline_interpret(
        ch, OlcEditMode::CLAN_INLINE, get_clan_schema(), command, argument, olc_clan_edit_help);
}

void clan_olc_show(CHAR_DATA *ch, OlcSession *sess, const std::string &field, const std::string &value, int term_width)
{
    olc_show_typed(ch, sess, olc_session_working_as<CLAN_DATA>(sess), get_clan_schema(), field, value, term_width);
}

void clan_olc_show_help(CHAR_DATA *ch, const std::string &field)
{
    olc_show_help_typed(ch, get_clan_schema(), field);
}

void clan_olc_set_field(CHAR_DATA *ch, OlcSession *sess, const std::string &field, const std::string &value)
{
    std::string sanitized = value;
    smash_tilde(sanitized);
    olc_set_typed(ch, sess, olc_session_working_as<CLAN_DATA>(sess), get_clan_schema(), field, sanitized);
}

bool clan_olc_is_field_name(const std::string &cmd)
{
    return olc_schema_has_field_name(get_clan_schema(), cmd);
}

bool clan_olc_finish_editor(CHAR_DATA *ch, OlcSession *sess)
{
    return olc_finish_editor_substate_typed(
        ch, sess, get_clan_schema(), olc_session_working_as<CLAN_DATA>(sess));
}

void clan_olc_custom_show_full(CHAR_DATA *ch, void *working_copy, bool show_help, int term_width)
{
    olc_show_clan(ch, static_cast<CLAN_DATA *>(working_copy), show_help, term_width);
}

const OlcOps clan_olc_ops =
{
    clan_olc_clone,
    clan_olc_free_clone,
    clan_olc_apply_changes,
    clan_olc_save,
    nullptr,
    nullptr,
    olc_clan_edit_interpret,
    OlcInterpretStage::EARLY,
    clan_olc_show,
    clan_olc_show_help,
    clan_olc_set_field,
    olc_clan_edit_revert,
    clan_olc_is_field_name,
    clan_olc_finish_editor,
    clan_olc_custom_show_full
};

// ---------------------------------------------------------------------------
// SKILL OlcOps
// ---------------------------------------------------------------------------

void *skill_olc_clone(const void *src_ptr)
{
    const SKILLTYPE *src = static_cast<const SKILLTYPE *>(src_ptr);
    if (!src)
        return nullptr;

    SKILLTYPE *dst = nullptr;
    CREATE(dst, SKILLTYPE, 1);
    dst->name = str_dup(src->name ? src->name : "");
    dst->spell_fun = src->spell_fun;
    dst->skill_fun = src->skill_fun;
    dst->target = src->target;
    dst->minimum_position = src->minimum_position;
    dst->slot = src->slot;
    dst->min_mana = src->min_mana;
    dst->beats = src->beats;
    dst->noun_damage = str_dup(src->noun_damage ? src->noun_damage : "");
    dst->msg_off = str_dup(src->msg_off ? src->msg_off : "");
    dst->guild = src->guild;
    dst->min_level = src->min_level;
    dst->type = src->type;
    dst->flags = src->flags;
    dst->hit_char = src->hit_char ? str_dup(src->hit_char) : nullptr;
    dst->hit_vict = src->hit_vict ? str_dup(src->hit_vict) : nullptr;
    dst->hit_room = src->hit_room ? str_dup(src->hit_room) : nullptr;
    dst->miss_char = src->miss_char ? str_dup(src->miss_char) : nullptr;
    dst->miss_vict = src->miss_vict ? str_dup(src->miss_vict) : nullptr;
    dst->miss_room = src->miss_room ? str_dup(src->miss_room) : nullptr;
    dst->die_char = src->die_char ? str_dup(src->die_char) : nullptr;
    dst->die_vict = src->die_vict ? str_dup(src->die_vict) : nullptr;
    dst->die_room = src->die_room ? str_dup(src->die_room) : nullptr;
    dst->imm_char = src->imm_char ? str_dup(src->imm_char) : nullptr;
    dst->imm_vict = src->imm_vict ? str_dup(src->imm_vict) : nullptr;
    dst->imm_room = src->imm_room ? str_dup(src->imm_room) : nullptr;
    dst->dice = src->dice ? str_dup(src->dice) : nullptr;
    dst->value = src->value;
    dst->saves = src->saves;
    dst->difficulty = src->difficulty;
    dst->affects = clone_smaug_affects(src->affects);
    dst->components = src->components ? str_dup(src->components) : nullptr;
    dst->teachers = src->teachers ? str_dup(src->teachers) : nullptr;
    dst->participants = src->participants;
    dst->userec = src->userec;
    dst->alignment = src->alignment;
    return dst;
}

void skill_olc_free_clone(void *obj)
{
    SKILLTYPE *skill = static_cast<SKILLTYPE *>(obj);
    if (!skill)
        return;

    if (skill->name)        STR_DISPOSE(skill->name);
    if (skill->noun_damage) STR_DISPOSE(skill->noun_damage);
    if (skill->msg_off)     STR_DISPOSE(skill->msg_off);
    if (skill->hit_char)    STR_DISPOSE(skill->hit_char);
    if (skill->hit_vict)    STR_DISPOSE(skill->hit_vict);
    if (skill->hit_room)    STR_DISPOSE(skill->hit_room);
    if (skill->miss_char)   STR_DISPOSE(skill->miss_char);
    if (skill->miss_vict)   STR_DISPOSE(skill->miss_vict);
    if (skill->miss_room)   STR_DISPOSE(skill->miss_room);
    if (skill->die_char)    STR_DISPOSE(skill->die_char);
    if (skill->die_vict)    STR_DISPOSE(skill->die_vict);
    if (skill->die_room)    STR_DISPOSE(skill->die_room);
    if (skill->imm_char)    STR_DISPOSE(skill->imm_char);
    if (skill->imm_vict)    STR_DISPOSE(skill->imm_vict);
    if (skill->imm_room)    STR_DISPOSE(skill->imm_room);
    if (skill->dice)        STR_DISPOSE(skill->dice);
    if (skill->components)  STR_DISPOSE(skill->components);
    if (skill->teachers)    STR_DISPOSE(skill->teachers);
    free_smaug_affects(skill->affects);
    skill->affects = nullptr;
    DISPOSE(skill);
}

void replace_nohash_str(char *&dst, const char *src, bool allow_null = true)
{
    if (dst)
        STR_DISPOSE(dst);
    if (src && (src[0] != '\0' || !allow_null))
        dst = str_dup(src);
    else if (!allow_null)
        dst = str_dup("");
    else
        dst = nullptr;
}

void skill_olc_apply_changes(void *original, void *working)
{
    SKILLTYPE *dst = static_cast<SKILLTYPE *>(original);
    SKILLTYPE *src = static_cast<SKILLTYPE *>(working);
    if (!dst || !src)
        return;

    replace_nohash_str(dst->name, src->name, false);
    dst->spell_fun = src->spell_fun;
    dst->skill_fun = src->skill_fun;
    dst->target = src->target;
    dst->minimum_position = src->minimum_position;
    dst->slot = src->slot;
    dst->min_mana = src->min_mana;
    dst->beats = src->beats;
    replace_nohash_str(dst->noun_damage, src->noun_damage, false);
    replace_nohash_str(dst->msg_off, src->msg_off, false);
    dst->guild = src->guild;
    dst->min_level = src->min_level;
    dst->type = src->type;
    dst->flags = src->flags;
    replace_nohash_str(dst->hit_char, src->hit_char, true);
    replace_nohash_str(dst->hit_vict, src->hit_vict, true);
    replace_nohash_str(dst->hit_room, src->hit_room, true);
    replace_nohash_str(dst->miss_char, src->miss_char, true);
    replace_nohash_str(dst->miss_vict, src->miss_vict, true);
    replace_nohash_str(dst->miss_room, src->miss_room, true);
    replace_nohash_str(dst->die_char, src->die_char, true);
    replace_nohash_str(dst->die_vict, src->die_vict, true);
    replace_nohash_str(dst->die_room, src->die_room, true);
    replace_nohash_str(dst->imm_char, src->imm_char, true);
    replace_nohash_str(dst->imm_vict, src->imm_vict, true);
    replace_nohash_str(dst->imm_room, src->imm_room, true);
    replace_nohash_str(dst->dice, src->dice, true);
    dst->value = src->value;
    dst->saves = src->saves;
    dst->difficulty = src->difficulty;
    free_smaug_affects(dst->affects);
    dst->affects = clone_smaug_affects(src->affects);
    replace_nohash_str(dst->components, src->components, true);
    replace_nohash_str(dst->teachers, src->teachers, true);
    dst->participants = src->participants;
    dst->alignment = src->alignment;
}

void skill_olc_save(CHAR_DATA *ch, void * /*original*/)
{
    save_skill_table(ch ? resolve_game_context(ch->game) : GameContext::current());
}

bool olc_skill_edit_interpret(CHAR_DATA *ch, const std::string &command, const std::string &argument)
{
    return olc_generic_inline_interpret(
        ch, OlcEditMode::SKILL_INLINE, get_skill_schema(), command, argument, olc_skill_edit_help);
}

void skill_olc_show(CHAR_DATA *ch, OlcSession *sess, const std::string &field, const std::string &value, int term_width)
{
    olc_show_typed(ch, sess, olc_session_working_as<SKILLTYPE>(sess), get_skill_schema(), field, value, term_width);
}

void skill_olc_show_help(CHAR_DATA *ch, const std::string &field)
{
    olc_show_help_typed(ch, get_skill_schema(), field);
}

void skill_olc_set_field(CHAR_DATA *ch, OlcSession *sess, const std::string &field, const std::string &value)
{
    std::string sanitized = value;
    smash_tilde(sanitized);
    olc_set_typed(ch, sess, olc_session_working_as<SKILLTYPE>(sess), get_skill_schema(), field, sanitized);
}

bool skill_olc_is_field_name(const std::string &cmd)
{
    return olc_schema_has_field_name(get_skill_schema(), cmd);
}

bool skill_olc_finish_editor(CHAR_DATA *ch, OlcSession *sess)
{
    return olc_finish_editor_substate_typed(
        ch, sess, get_skill_schema(), olc_session_working_as<SKILLTYPE>(sess));
}

void skill_olc_custom_show_full(CHAR_DATA *ch, void *working_copy, bool show_help, int term_width)
{
    olc_show_skill(ch, static_cast<SKILLTYPE *>(working_copy), show_help, term_width);
}

const OlcOps skill_olc_ops =
{
    skill_olc_clone,
    skill_olc_free_clone,
    skill_olc_apply_changes,
    skill_olc_save,
    nullptr,
    nullptr,
    olc_skill_edit_interpret,
    OlcInterpretStage::EARLY,
    skill_olc_show,
    skill_olc_show_help,
    skill_olc_set_field,
    olc_skill_edit_revert,
    skill_olc_is_field_name,
    skill_olc_finish_editor,
    skill_olc_custom_show_full
};

// ---------------------------------------------------------------------------
// COMMAND OlcOps
// ---------------------------------------------------------------------------

void *command_olc_clone(const void *src_ptr)
{
    const CMDTYPE *src = static_cast<const CMDTYPE *>(src_ptr);
    if (!src)
        return nullptr;

    CMDTYPE *dst = nullptr;
    CREATE(dst, CMDTYPE, 1);
    dst->name = str_dup(src->name ? src->name : "");
    dst->do_fun = src->do_fun;
    dst->position = src->position;
    dst->level = src->level;
    dst->log = src->log;
    dst->commandgroup = src->commandgroup;
    dst->userec = src->userec;
    return dst;
}

void command_olc_free_clone(void *obj)
{
    CMDTYPE *cmd = static_cast<CMDTYPE *>(obj);
    if (!cmd)
        return;

    if (cmd->name)
        STR_DISPOSE(cmd->name);
    DISPOSE(cmd);
}

void command_olc_apply_changes(void *original, void *working)
{
    CMDTYPE *dst = static_cast<CMDTYPE *>(original);
    CMDTYPE *src = static_cast<CMDTYPE *>(working);
    if (!dst || !src)
        return;

    replace_nohash_str(dst->name, src->name, false);
    dst->do_fun = src->do_fun;
    dst->position = src->position;
    dst->level = src->level;
    dst->log = src->log;
    dst->commandgroup = src->commandgroup;
}

void command_olc_after_commit(CHAR_DATA *ch, void *original, void * /*working*/)
{
    CMDTYPE *cmd = static_cast<CMDTYPE *>(original);
    if (!cmd || !ch)
        return;

    GameContext *ctx = resolve_game_context(ch->game);
    if (cmd->name && cmd->name[0] != '\0')
    {
        const size_t target_bucket = command_hash_bucket(static_cast<unsigned char>(cmd->name[0]));
        bool in_target = false;
        for (CMDTYPE *cur = ctx->command_hash[target_bucket]; cur; cur = cur->next)
        {
            if (cur == cmd)
            {
                in_target = true;
                break;
            }
        }
        if (!in_target)
        {
            unlink_command_in_ctx(ctx, cmd);
            add_command_in_ctx(ctx, cmd);
        }
    }

    if (cmd->do_fun == do_switch)
        check_switches(FALSE);
}

void command_olc_save(CHAR_DATA *ch, void * /*original*/)
{
    save_commands(ch ? resolve_game_context(ch->game) : GameContext::current());
}

bool olc_command_edit_interpret(CHAR_DATA *ch, const std::string &command, const std::string &argument)
{
    return olc_generic_inline_interpret(
        ch, OlcEditMode::COMMAND_INLINE, get_command_schema(), command, argument, olc_command_edit_help);
}

void command_olc_show(CHAR_DATA *ch, OlcSession *sess, const std::string &field, const std::string &value, int term_width)
{
    olc_show_typed(ch, sess, olc_session_working_as<CMDTYPE>(sess), get_command_schema(), field, value, term_width);
}

void command_olc_show_help(CHAR_DATA *ch, const std::string &field)
{
    olc_show_help_typed(ch, get_command_schema(), field);
}

void command_olc_set_field(CHAR_DATA *ch, OlcSession *sess, const std::string &field, const std::string &value)
{
    std::string sanitized = value;
    smash_tilde(sanitized);
    olc_set_typed(ch, sess, olc_session_working_as<CMDTYPE>(sess), get_command_schema(), field, sanitized);
}

bool command_olc_is_field_name(const std::string &cmd)
{
    return olc_schema_has_field_name(get_command_schema(), cmd);
}

bool command_olc_finish_editor(CHAR_DATA *ch, OlcSession *sess)
{
    return olc_finish_editor_substate_typed(
        ch, sess, get_command_schema(), olc_session_working_as<CMDTYPE>(sess));
}

void command_olc_custom_show_full(CHAR_DATA *ch, void *working_copy, bool show_help, int term_width)
{
    olc_show_command(ch, static_cast<CMDTYPE *>(working_copy), show_help, term_width);
}

const OlcOps command_olc_ops =
{
    command_olc_clone,
    command_olc_free_clone,
    command_olc_apply_changes,
    command_olc_save,
    command_olc_after_commit,
    nullptr,
    olc_command_edit_interpret,
    OlcInterpretStage::EARLY,
    command_olc_show,
    command_olc_show_help,
    command_olc_set_field,
    olc_command_edit_revert,
    command_olc_is_field_name,
    command_olc_finish_editor,
    command_olc_custom_show_full
};

// ---------------------------------------------------------------------------
// HELP OlcOps
// ---------------------------------------------------------------------------

void *help_olc_clone(const void *src_ptr)
{
    const HELP_DATA *src = static_cast<const HELP_DATA *>(src_ptr);
    if (!src)
        return nullptr;

    HELP_DATA *dst = nullptr;
    CREATE(dst, HELP_DATA, 1);
    dst->game = src->game;
    dst->level = src->level;
    dst->keyword = str_dup(src->keyword ? src->keyword : "");
    dst->text = str_dup(src->text ? src->text : "");
    return dst;
}

void help_olc_free_clone(void *obj)
{
    HELP_DATA *help = static_cast<HELP_DATA *>(obj);
    if (!help)
        return;

    if (help->keyword)
        STR_DISPOSE(help->keyword);
    if (help->text)
        STR_DISPOSE(help->text);
    DISPOSE(help);
}

void help_olc_apply_changes(void *original, void *working)
{
    HELP_DATA *dst = static_cast<HELP_DATA *>(original);
    HELP_DATA *src = static_cast<HELP_DATA *>(working);
    if (!dst || !src)
        return;

    std::string kw = src->keyword ? src->keyword : "";
    std::string txt = src->text ? src->text : "";
    smash_tilde(kw);
    smash_tilde(txt);

    dst->level = src->level;
    replace_nohash_str(dst->keyword, kw.c_str(), false);
    replace_nohash_str(dst->text, txt.c_str(), false);

    if (dst->keyword && !str_cmp(dst->keyword, "greeting"))
        help_greeting = dst->text;
}

void help_olc_save(CHAR_DATA *ch, void *original)
{
    HELP_DATA *edited = static_cast<HELP_DATA *>(original);
    GameContext *ctx = ch ? resolve_game_context(ch->game)
                          : (edited && edited->game ? resolve_game_context(edited->game) : GameContext::current());

    log_string_plus("Saving help.are...", LOG_NORMAL, LEVEL_GREATER);
    rename("help.are", "help.are.bak");
    FCLOSE(fpReserve);

    FILE *fpout = fopen("help.are", "w");
    if (!fpout)
    {
        bug("hlpedit save: fopen help.are failed");
        perror("help.are");
        fpReserve = fopen(NULL_FILE, "r");
        if (ch)
            send_to_char("Failed to write help.are.\n", ch);
        return;
    }

    fprintf(fpout, "#AREA   Help Index~\n\n#HELPS\n\n");
    for (HELP_DATA *pHelp = ctx->first_help; pHelp; pHelp = pHelp->next)
    {
        fprintf(fpout, "%d %s~\n%s~\n\n",
            pHelp->level,
            pHelp->keyword ? pHelp->keyword : "",
            help_fix(pHelp->text));
    }
    fprintf(fpout, "0 $~\n\n\n#$\n");
    FCLOSE(fpout);
    fpReserve = fopen(NULL_FILE, "r");
}

bool olc_help_edit_interpret(CHAR_DATA *ch, const std::string &command, const std::string &argument)
{
    return olc_generic_inline_interpret(
        ch, OlcEditMode::HELP_INLINE, get_help_schema(), command, argument, olc_help_edit_help);
}

void help_olc_show(CHAR_DATA *ch, OlcSession *sess, const std::string &field, const std::string &value, int term_width)
{
    olc_show_typed(ch, sess, olc_session_working_as<HELP_DATA>(sess), get_help_schema(), field, value, term_width);
}

void help_olc_show_help(CHAR_DATA *ch, const std::string &field)
{
    olc_show_help_typed(ch, get_help_schema(), field);
}

void help_olc_set_field(CHAR_DATA *ch, OlcSession *sess, const std::string &field, const std::string &value)
{
    std::string sanitized = value;
    smash_tilde(sanitized);
    olc_set_typed(ch, sess, olc_session_working_as<HELP_DATA>(sess), get_help_schema(), field, sanitized);
}

bool help_olc_is_field_name(const std::string &cmd)
{
    return olc_schema_has_field_name(get_help_schema(), cmd);
}

bool help_olc_finish_editor(CHAR_DATA *ch, OlcSession *sess)
{
    return olc_finish_editor_substate_typed(
        ch, sess, get_help_schema(), olc_session_working_as<HELP_DATA>(sess));
}

void help_olc_custom_show_full(CHAR_DATA *ch, void *working_copy, bool show_help, int term_width)
{
    olc_show_help_entry(ch, static_cast<HELP_DATA *>(working_copy), show_help, term_width);
}

const OlcOps help_olc_ops =
{
    help_olc_clone,
    help_olc_free_clone,
    help_olc_apply_changes,
    help_olc_save,
    nullptr,
    nullptr,
    olc_help_edit_interpret,
    OlcInterpretStage::EARLY,
    help_olc_show,
    help_olc_show_help,
    help_olc_set_field,
    olc_help_edit_revert,
    help_olc_is_field_name,
    help_olc_finish_editor,
    help_olc_custom_show_full
};

} // namespace

// ---------------------------------------------------------------------------
// Schemas
// ---------------------------------------------------------------------------

const OlcSchema<CLAN_DATA> *get_clan_schema()
{
    static std::vector<OlcField<CLAN_DATA>> clan_fields =
    {
        OlcField<CLAN_DATA>{
            "name",
            OlcValueType::STRING,
            nullptr,
            OlcMetaType::NONE,
            nullptr,
            nullptr,
            [](CLAN_DATA *clan) -> std::string { return get_str_field(clan->name); },
            [](CHAR_DATA *ch, CLAN_DATA *clan, const std::string &value) -> bool
            {
                std::string clean = trim_copy(value);
                if (clean.empty())
                    return false;
                GameContext *ctx = resolve_game_context(ch ? ch->game : clan->game);
                const void *orig = (ch && ch->desc && ch->desc->olc) ? ch->desc->olc->original : nullptr;
                CLAN_DATA *existing = find_clan_in_ctx(ctx, clean);
                if (existing && existing != orig)
                {
                    if (ch)
                        send_to_char("Another clan already uses that name.\n", ch);
                    return false;
                }
                return set_str_field(clan->name, clean);
            },
            nullptr,
            0,
            "Clan or organization display name",
            INT_MIN,
            INT_MAX,
            false
        },
        OlcField<CLAN_DATA>{
            "filename",
            OlcValueType::STRING,
            nullptr,
            OlcMetaType::NONE,
            nullptr,
            nullptr,
            [](CLAN_DATA *clan) -> std::string { return get_str_field(clan->filename); },
            [](CHAR_DATA *ch, CLAN_DATA *clan, const std::string &value) -> bool
            {
                std::string clean = trim_copy(value);
                if (!is_valid_realm_filename(clean))
                {
                    if (ch)
                        send_to_char("Invalid filename (use letters, digits, '.', '_', '-'; no '..').\n", ch);
                    return false;
                }
                GameContext *ctx = resolve_game_context(ch ? ch->game : clan->game);
                const void *orig = (ch && ch->desc && ch->desc->olc) ? ch->desc->olc->original : nullptr;
                for (CLAN_DATA *other = ctx->first_clan; other; other = other->next)
                {
                    if (other != orig && other->filename && !str_cmp(other->filename, clean))
                    {
                        if (ch)
                            send_to_char("That clan filename is already in use.\n", ch);
                        return false;
                    }
                }
                return set_str_field_nohash(clan->filename, clean);
            },
            nullptr,
            0,
            "Clan data filename under clan directory",
            INT_MIN,
            INT_MAX,
            false
        },
        make_olc_editor_field<CLAN_DATA>("description", &CLAN_DATA::description, SUB_CLAN_DESC,
            "Clan description (opens interactive line editor)"),
        make_olc_string_field<CLAN_DATA>("leader", &CLAN_DATA::leader,
            "Head clan leader name"),
        make_olc_string_field<CLAN_DATA>("number1", &CLAN_DATA::number1,
            "First officer name"),
        make_olc_string_field<CLAN_DATA>("number2", &CLAN_DATA::number2,
            "Second officer name"),
        make_olc_enum_legacy_field<CLAN_DATA>("type", &CLAN_DATA::clan_type, olc_clan_type_names,
            "Clan type (plain, crime, guild, subclan)"),
        make_olc_int_field<CLAN_DATA>("members", &CLAN_DATA::members,
            "Number of clan members", 0, 100000),
        make_olc_custom_value_field<CLAN_DATA>(
            "funds",
            OlcValueType::INT,
            nullptr,
            OlcMetaType::NONE,
            [](CLAN_DATA *clan, const std::string &value) -> bool
            {
                long v = 0;
                if (!parse_strict_long(value, v) || v < 0)
                    return false;
                clan->funds = v;
                return true;
            },
            [](CLAN_DATA *clan) -> std::string { return std::to_string(clan->funds); },
            "Clan treasury funds",
            0,
            INT_MAX
        ),
        make_olc_int_field<CLAN_DATA>("board", &CLAN_DATA::board,
            "Vnum of clan message board", 0, INT_MAX),
        make_olc_int_field<CLAN_DATA>("storeroom", &CLAN_DATA::storeroom,
            "Vnum of clan storeroom", 0, INT_MAX),
        make_olc_int_field<CLAN_DATA>("jail", &CLAN_DATA::jail,
            "Vnum of clan jail room", 0, INT_MAX),
        make_olc_int_field<CLAN_DATA>("enlistroom1", &CLAN_DATA::enlistroom1,
            "Vnum of first enlistment room", 0, INT_MAX),
        make_olc_int_field<CLAN_DATA>("enlistroom2", &CLAN_DATA::enlistroom2,
            "Vnum of second enlistment room", 0, INT_MAX),
        make_olc_int_field<CLAN_DATA>("guard1", &CLAN_DATA::guard1,
            "Mob vnum for guard type 1", 0, INT_MAX),
        make_olc_int_field<CLAN_DATA>("guard2", &CLAN_DATA::guard2,
            "Mob vnum for guard type 2", 0, INT_MAX),
        make_olc_int_field<CLAN_DATA>("patrol1", &CLAN_DATA::patrol1,
            "Mob vnum for patrol type 1", 0, INT_MAX),
        make_olc_int_field<CLAN_DATA>("patrol2", &CLAN_DATA::patrol2,
            "Mob vnum for patrol type 2", 0, INT_MAX),
        make_olc_int_field<CLAN_DATA>("trooper1", &CLAN_DATA::trooper1,
            "Mob vnum for trooper type 1", 0, INT_MAX),
        make_olc_int_field<CLAN_DATA>("trooper2", &CLAN_DATA::trooper2,
            "Mob vnum for trooper type 2", 0, INT_MAX),
        make_olc_int_field<CLAN_DATA>("pkills", &CLAN_DATA::pkills,
            "Clan player kills", 0, INT_MAX),
        make_olc_int_field<CLAN_DATA>("pdeaths", &CLAN_DATA::pdeaths,
            "Clan player deaths", 0, INT_MAX),
        make_olc_int_field<CLAN_DATA>("mkills", &CLAN_DATA::mkills,
            "Clan mob kills", 0, INT_MAX),
        make_olc_int_field<CLAN_DATA>("mdeaths", &CLAN_DATA::mdeaths,
            "Clan mob deaths", 0, INT_MAX),
    };

    static OlcSchema<CLAN_DATA> clan_schema;
    clan_schema.name = "clan";
    clan_schema.fields = &clan_fields;
    return &clan_schema;
}

const OlcSchema<SKILLTYPE> *get_skill_schema()
{
    static std::vector<OlcField<SKILLTYPE>> skill_fields =
    {
        make_olc_custom_value_field<SKILLTYPE>(
            "name", OlcValueType::STRING, nullptr, OlcMetaType::NONE,
            [](SKILLTYPE *sk, const std::string &value) -> bool
            {
                std::string clean = trim_copy(value);
                if (clean.empty())
                    return false;
                return set_str_field_nohash(sk->name, clean);
            },
            [](SKILLTYPE *sk) -> std::string { return get_str_field(sk->name); },
            "Name of skill or spell"
        ),
        make_olc_enum_flag_field<SKILLTYPE>("type", &SKILLTYPE::type, skill_tname,
            "Skill category (unknown, Spell, Skill, Weapon, Tongue, Herb)"),
        make_olc_custom_value_field<SKILLTYPE>(
            "code", OlcValueType::STRING, nullptr, OlcMetaType::NONE,
            [](SKILLTYPE *sk, const std::string &value) -> bool
            {
                std::string clean = trim_copy(value);
                if (clean.empty())
                    return false;
                if (!str_cmp(clean, "none") || !str_cmp(clean, "clear"))
                {
                    sk->spell_fun = nullptr;
                    sk->skill_fun = nullptr;
                    return true;
                }
                if (SPELL_FUN *sfun = spell_function(clean); sfun != spell_notfound)
                {
                    sk->spell_fun = sfun;
                    sk->skill_fun = nullptr;
                    return true;
                }
                if (DO_FUN *dfun = skill_function(clean); dfun != skill_notfound)
                {
                    sk->skill_fun = dfun;
                    sk->spell_fun = nullptr;
                    return true;
                }
                return false;
            },
            [](SKILLTYPE *sk) -> std::string
            {
                if (sk->skill_fun)
                    return skill_name(sk->skill_fun);
                if (sk->spell_fun)
                    return spell_name(sk->spell_fun);
                return "none";
            },
            "Handler function (do_* or spell_*)"
        ),
        make_olc_enum_legacy_field<SKILLTYPE>("target", &SKILLTYPE::target, olc_skill_target_names,
            "Legal target mode (ignore, offensive, defensive, self, objinv, semioffensive)"),
        make_olc_custom_value_field<SKILLTYPE>(
            "minpos", OlcValueType::ENUM, static_cast<const void *>(olc_position_names), OlcMetaType::ENUM_LEGACY,
            [](SKILLTYPE *sk, const std::string &value) -> bool
            {
                int pos = lookup_legacy_or_int(value, olc_position_names, POS_DEAD, POS_DRAG);
                if (pos < 0)
                    return false;
                sk->minimum_position = static_cast<sh_int>(pos);
                return true;
            },
            [](SKILLTYPE *sk) -> std::string
            {
                return get_enum_legacy_field(sk->minimum_position, olc_position_names);
            },
            "Minimum character position required",
            POS_DEAD, POS_DRAG
        ),
        make_olc_int_field<SKILLTYPE>("slot", &SKILLTYPE::slot,
            "Object loading spell slot", 0, 30000),
        make_olc_int_field<SKILLTYPE>("mana", &SKILLTYPE::min_mana,
            "Minimum mana cost", 0, 2000),
        make_olc_int_field<SKILLTYPE>("beats", &SKILLTYPE::beats,
            "Round lag in pulses", 0, 120),
        make_olc_int_field<SKILLTYPE>("guild", &SKILLTYPE::guild,
            "Guild/ability index (-1 for none)", -1, 100),
        make_olc_int_field<SKILLTYPE>("minlevel", &SKILLTYPE::min_level,
            "Minimum level required", 1, MAX_SKILL_LEVEL),
        make_olc_int_field<SKILLTYPE>("value", &SKILLTYPE::value,
            "Misc numeric value", INT_MIN, INT_MAX),
        make_olc_int_field<SKILLTYPE>("alignment", &SKILLTYPE::alignment,
            "Force alignment requirement", -1000, 1000),
        make_olc_int_field<SKILLTYPE>("difficulty", &SKILLTYPE::difficulty,
            "Difficulty modifier", -128, 127),
        make_olc_int_field<SKILLTYPE>("participants", &SKILLTYPE::participants,
            "Required participant count", 0, 127),
        make_olc_custom_value_field<SKILLTYPE>(
            "saves", OlcValueType::ENUM, static_cast<const void *>(olc_skill_saves_names), OlcMetaType::ENUM_LEGACY,
            [](SKILLTYPE *sk, const std::string &value) -> bool
            {
                int v = lookup_legacy_or_int(value, olc_skill_saves_names, 0, 5);
                if (v < 0)
                    return false;
                sk->saves = static_cast<char>(v);
                return true;
            },
            [](SKILLTYPE *sk) -> std::string
            {
                return get_enum_legacy_field(static_cast<unsigned char>(sk->saves), olc_skill_saves_names);
            },
            "Saving throw type"
        ),
        make_olc_custom_value_field<SKILLTYPE>(
            "damtype", OlcValueType::ENUM, static_cast<const void *>(olc_skill_damage_names), OlcMetaType::ENUM_LEGACY,
            [](SKILLTYPE *sk, const std::string &value) -> bool
            {
                int v = lookup_legacy_or_int(value, olc_skill_damage_names, 0, 7);
                if (v < 0)
                    return false;
                set_skill_packed_bits(sk, 0, 7U, static_cast<unsigned int>(v));
                return true;
            },
            [](SKILLTYPE *sk) -> std::string
            {
                return get_enum_legacy_field(static_cast<int>(skill_packed_bits(sk, 0, 7U)), olc_skill_damage_names);
            },
            "Spell damage element"
        ),
        make_olc_custom_value_field<SKILLTYPE>(
            "acttype", OlcValueType::ENUM, static_cast<const void *>(olc_skill_action_names), OlcMetaType::ENUM_LEGACY,
            [](SKILLTYPE *sk, const std::string &value) -> bool
            {
                int v = lookup_legacy_or_int(value, olc_skill_action_names, 0, 7);
                if (v < 0)
                    return false;
                set_skill_packed_bits(sk, 3, 7U, static_cast<unsigned int>(v));
                return true;
            },
            [](SKILLTYPE *sk) -> std::string
            {
                return get_enum_legacy_field(static_cast<int>(skill_packed_bits(sk, 3, 7U)), olc_skill_action_names);
            },
            "Spell action category"
        ),
        make_olc_custom_value_field<SKILLTYPE>(
            "classtype", OlcValueType::ENUM, static_cast<const void *>(olc_skill_class_names), OlcMetaType::ENUM_LEGACY,
            [](SKILLTYPE *sk, const std::string &value) -> bool
            {
                int v = lookup_legacy_or_int(value, olc_skill_class_names, 0, 7);
                if (v < 0)
                    return false;
                set_skill_packed_bits(sk, 6, 7U, static_cast<unsigned int>(v));
                return true;
            },
            [](SKILLTYPE *sk) -> std::string
            {
                return get_enum_legacy_field(static_cast<int>(skill_packed_bits(sk, 6, 7U)), olc_skill_class_names);
            },
            "Spell class category"
        ),
        make_olc_custom_value_field<SKILLTYPE>(
            "powertype", OlcValueType::ENUM, static_cast<const void *>(olc_skill_power_names), OlcMetaType::ENUM_LEGACY,
            [](SKILLTYPE *sk, const std::string &value) -> bool
            {
                int v = lookup_legacy_or_int(value, olc_skill_power_names, 0, 3);
                if (v < 0)
                    return false;
                set_skill_packed_bits(sk, 9, 3U, static_cast<unsigned int>(v));
                return true;
            },
            [](SKILLTYPE *sk) -> std::string
            {
                return get_enum_legacy_field(static_cast<int>(skill_packed_bits(sk, 9, 3U)), olc_skill_power_names);
            },
            "Spell power tier"
        ),
        make_olc_custom_value_field<SKILLTYPE>(
            "flags", OlcValueType::FLAG, static_cast<const void *>(olc_skill_flag_names), OlcMetaType::ENUM_LEGACY,
            [](SKILLTYPE *sk, const std::string &value) -> bool { return apply_skill_flags_string(sk, value); },
            [](SKILLTYPE *sk) -> std::string { return skill_flags_to_string(sk); },
            "Spell flags (+flag / -flag / !flag / none)"
        ),
        make_olc_string_nohash_field<SKILLTYPE>("dammsg", &SKILLTYPE::noun_damage,
            "Damage noun message"),
        make_olc_string_nohash_field<SKILLTYPE>("wearoff", &SKILLTYPE::msg_off,
            "Wear-off message"),
        make_olc_string_nohash_field<SKILLTYPE>("dice", &SKILLTYPE::dice,
            "Damage/effect dice expression"),
        make_olc_string_nohash_field<SKILLTYPE>("components", &SKILLTYPE::components,
            "Required spell components"),
        make_olc_string_nohash_field<SKILLTYPE>("teachers", &SKILLTYPE::teachers,
            "Special teacher mob vnums"),
        make_olc_string_nohash_field<SKILLTYPE>("hitchar", &SKILLTYPE::hit_char,
            "Success message to caster"),
        make_olc_string_nohash_field<SKILLTYPE>("hitvict", &SKILLTYPE::hit_vict,
            "Success message to victim"),
        make_olc_string_nohash_field<SKILLTYPE>("hitroom", &SKILLTYPE::hit_room,
            "Success message to room"),
        make_olc_string_nohash_field<SKILLTYPE>("misschar", &SKILLTYPE::miss_char,
            "Miss message to caster"),
        make_olc_string_nohash_field<SKILLTYPE>("missvict", &SKILLTYPE::miss_vict,
            "Miss message to victim"),
        make_olc_string_nohash_field<SKILLTYPE>("missroom", &SKILLTYPE::miss_room,
            "Miss message to room"),
        make_olc_string_nohash_field<SKILLTYPE>("diechar", &SKILLTYPE::die_char,
            "Kill message to caster"),
        make_olc_string_nohash_field<SKILLTYPE>("dievict", &SKILLTYPE::die_vict,
            "Kill message to victim"),
        make_olc_string_nohash_field<SKILLTYPE>("dieroom", &SKILLTYPE::die_room,
            "Kill message to room"),
        make_olc_string_nohash_field<SKILLTYPE>("immchar", &SKILLTYPE::imm_char,
            "Immune message to caster"),
        make_olc_string_nohash_field<SKILLTYPE>("immvict", &SKILLTYPE::imm_vict,
            "Immune message to victim"),
        make_olc_string_nohash_field<SKILLTYPE>("immroom", &SKILLTYPE::imm_room,
            "Immune message to room"),
        make_olc_custom_editor_field<SKILLTYPE>(
            "affect", OlcMetaType::LIST,
            [](CHAR_DATA *ch, SKILLTYPE *sk) -> bool { return olc_skill_edit_affect_field(ch, sk); },
            [](SKILLTYPE *sk) -> std::string { return skill_affect_summary(sk); },
            nullptr, 0,
            "Manage skill affects (affect add <loc> <mod> [dur] [bv] | affect delete <#>)",
            true
        ),
    };

    static OlcSchema<SKILLTYPE> skill_schema;
    skill_schema.name = "skill";
    skill_schema.fields = &skill_fields;
    return &skill_schema;
}

const OlcSchema<CMDTYPE> *get_command_schema()
{
    static std::vector<OlcField<CMDTYPE>> command_fields =
    {
        OlcField<CMDTYPE>{
            "name",
            OlcValueType::STRING,
            nullptr,
            OlcMetaType::NONE,
            nullptr,
            nullptr,
            [](CMDTYPE *cmd) -> std::string { return get_str_field(cmd->name); },
            [](CHAR_DATA *ch, CMDTYPE *cmd, const std::string &value) -> bool
            {
                std::string word;
                one_argument(value, word);
                if (word.empty())
                    return false;

                GameContext *ctx = resolve_game_context(ch ? ch->game : nullptr);
                const void *orig = (ch && ch->desc && ch->desc->olc) ? ch->desc->olc->original : nullptr;
                if (command_name_exists_in_ctx(ctx, word, orig))
                {
                    if (ch)
                        ch_printf(ch, "There is already a command named %s.\n", word.c_str());
                    return false;
                }
                return set_str_field_nohash(cmd->name, word);
            },
            nullptr,
            0,
            "Command name",
            INT_MIN,
            INT_MAX,
            false
        },
        make_olc_custom_value_field<CMDTYPE>(
            "code", OlcValueType::STRING, nullptr, OlcMetaType::NONE,
            [](CMDTYPE *cmd, const std::string &value) -> bool
            {
                std::string clean = trim_copy(value);
                if (clean.empty())
                    return false;
                DO_FUN *fun = skill_function(clean);
                if (fun == skill_notfound)
                    return false;
                cmd->do_fun = fun;
                return true;
            },
            [](CMDTYPE *cmd) -> std::string
            {
                return cmd->do_fun ? skill_name(cmd->do_fun) : "none";
            },
            "Handler function (do_*)"
        ),
        OlcField<CMDTYPE>{
            "level",
            OlcValueType::INT,
            nullptr,
            OlcMetaType::NONE,
            nullptr,
            nullptr,
            [](CMDTYPE *cmd) -> std::string { return get_int_field(cmd->level); },
            [](CHAR_DATA *ch, CMDTYPE *cmd, const std::string &value) -> bool
            {
                int lev = 0;
                if (!olc_format_parse_strict_int(value, lev))
                    return false;
                int max_lev = ch ? get_trust(ch) : MAX_LEVEL;
                if (lev < 0 || lev > max_lev)
                    return false;
                cmd->level = static_cast<sh_int>(lev);
                return true;
            },
            nullptr,
            0,
            "Minimum trust/level required to execute command",
            0,
            MAX_LEVEL,
            false
        },
        make_olc_custom_value_field<CMDTYPE>(
            "position", OlcValueType::ENUM, static_cast<const void *>(olc_position_names), OlcMetaType::ENUM_LEGACY,
            [](CMDTYPE *cmd, const std::string &value) -> bool
            {
                int pos = lookup_legacy_or_int(value, olc_position_names, POS_DEAD, POS_DRAG);
                if (pos < 0)
                    return false;
                cmd->position = static_cast<sh_int>(pos);
                return true;
            },
            [](CMDTYPE *cmd) -> std::string
            {
                return get_enum_legacy_field(cmd->position, olc_position_names);
            },
            "Minimum position required (dead..drag or 0..11)",
            POS_DEAD, POS_DRAG
        ),
        make_olc_custom_value_field<CMDTYPE>(
            "log", OlcValueType::ENUM, static_cast<const void *>(olc_log_names), OlcMetaType::ENUM_LEGACY,
            [](CMDTYPE *cmd, const std::string &value) -> bool
            {
                int lv = lookup_legacy_or_int(value, olc_log_names, LOG_NORMAL, LOG_ALL);
                if (lv < 0)
                    return false;
                cmd->log = static_cast<sh_int>(lv);
                return true;
            },
            [](CMDTYPE *cmd) -> std::string
            {
                return get_enum_legacy_field(cmd->log, olc_log_names);
            },
            "Command logging policy (normal, always, never, build, high, comm, all)",
            LOG_NORMAL, LOG_ALL
        ),
        make_olc_flag_field<CMDTYPE>("commandgroup", &CMDTYPE::commandgroup, command_groups,
            "Command group permissions (+flag / -flag)"),
    };

    static OlcSchema<CMDTYPE> command_schema;
    command_schema.name = "command";
    command_schema.fields = &command_fields;
    return &command_schema;
}

const OlcSchema<HELP_DATA> *get_help_schema()
{
    static std::vector<OlcField<HELP_DATA>> help_fields =
    {
        make_olc_custom_value_field<HELP_DATA>(
            "keyword", OlcValueType::STRING, nullptr, OlcMetaType::NONE,
            [](HELP_DATA *help, const std::string &value) -> bool
            {
                std::string clean = trim_copy(value);
                if (clean.empty())
                    return false;
                return set_str_field_nohash(help->keyword, strupper(clean));
            },
            [](HELP_DATA *help) -> std::string { return get_str_field(help->keyword); },
            "Help lookup keywords (space-separated, stored uppercase)"
        ),
        OlcField<HELP_DATA>{
            "level",
            OlcValueType::INT,
            nullptr,
            OlcMetaType::NONE,
            nullptr,
            nullptr,
            [](HELP_DATA *help) -> std::string { return get_int_field(help->level); },
            [](CHAR_DATA *ch, HELP_DATA *help, const std::string &value) -> bool
            {
                int lev = 0;
                if (!olc_format_parse_strict_int(value, lev))
                    return false;
                int max_lev = ch ? get_trust(ch) : MAX_LEVEL;
                if (lev < -1 || lev > max_lev)
                    return false;
                help->level = static_cast<sh_int>(lev);
                return true;
            },
            nullptr,
            0,
            "Minimum trust level to view help (-1 hides header)",
            -1,
            MAX_LEVEL,
            false
        },
        make_olc_editor_nohash_field<HELP_DATA>("text", &HELP_DATA::text, SUB_HELP_EDIT,
            "Help body text (opens interactive line editor)"),
    };

    static OlcSchema<HELP_DATA> help_schema;
    help_schema.name = "help";
    help_schema.fields = &help_fields;
    return &help_schema;
}

// ---------------------------------------------------------------------------
// Show Functions
// ---------------------------------------------------------------------------

void olc_show_clan(CHAR_DATA *ch, CLAN_DATA *clan, bool show_help, int term_width)
{
    (void)show_help;
    (void)term_width;
    if (!ch || !clan)
        return;

    ch_printf(ch, "%s[Clan %s]%s File: %s%s%s  Type: %s%s%s\n",
        OLC_COL_HEADER,
        clan->name ? clan->name : "(none)",
        OLC_COL_RESET,
        OLC_COL_STRING,
        clan->filename ? clan->filename : "(none)",
        OLC_COL_RESET,
        OLC_COL_ENUM,
        get_enum_legacy_field(clan->clan_type, olc_clan_type_names).c_str(),
        OLC_COL_RESET);
    ch_printf(ch, "Leader: %s%s%s  Number1: %s%s%s  Number2: %s%s%s\n",
        OLC_COL_STRING, clan->leader ? clan->leader : "", OLC_COL_RESET,
        OLC_COL_STRING, clan->number1 ? clan->number1 : "", OLC_COL_RESET,
        OLC_COL_STRING, clan->number2 ? clan->number2 : "", OLC_COL_RESET);
    ch_printf(ch, "Members: %s%d%s  Funds: %s%ld%s  Board: %s%d%s  Storeroom: %s%d%s  Jail: %s%d%s\n",
        OLC_COL_INT, clan->members, OLC_COL_RESET,
        OLC_COL_INT, clan->funds, OLC_COL_RESET,
        OLC_COL_INT, clan->board, OLC_COL_RESET,
        OLC_COL_INT, clan->storeroom, OLC_COL_RESET,
        OLC_COL_INT, clan->jail, OLC_COL_RESET);
    ch_printf(ch, "Enlist1: %s%d%s  Enlist2: %s%d%s  Guards: %s%d/%d%s  Patrols: %s%d/%d%s  Troopers: %s%d/%d%s\n",
        OLC_COL_INT, clan->enlistroom1, OLC_COL_RESET,
        OLC_COL_INT, clan->enlistroom2, OLC_COL_RESET,
        OLC_COL_INT, clan->guard1, clan->guard2, OLC_COL_RESET,
        OLC_COL_INT, clan->patrol1, clan->patrol2, OLC_COL_RESET,
        OLC_COL_INT, clan->trooper1, clan->trooper2, OLC_COL_RESET);
    ch_printf(ch, "PKills/Deaths: %s%d/%d%s  MKills/Deaths: %s%d/%d%s\n",
        OLC_COL_INT, clan->pkills, clan->pdeaths, OLC_COL_RESET,
        OLC_COL_INT, clan->mkills, clan->mdeaths, OLC_COL_RESET);
    ch_printf(ch, "Description:\n%s%s%s\n",
        OLC_COL_STRING,
        (clan->description && clan->description[0]) ? clan->description : "(none)",
        OLC_COL_RESET);
}

void olc_show_skill(CHAR_DATA *ch, SKILLTYPE *skill, bool show_help, int term_width)
{
    (void)show_help;
    (void)term_width;
    if (!ch || !skill)
        return;

    const char *code_str = skill->skill_fun ? skill_name(skill->skill_fun)
                         : (skill->spell_fun ? spell_name(skill->spell_fun) : "none");

    ch_printf(ch, "%s[Skill '%s']%s Type: %s%s%s  Code: %s%s%s\n",
        OLC_COL_HEADER,
        skill->name ? skill->name : "(none)",
        OLC_COL_RESET,
        OLC_COL_ENUM,
        get_enum_flag_field(skill->type, skill_tname).c_str(),
        OLC_COL_RESET,
        OLC_COL_STRING,
        code_str,
        OLC_COL_RESET);
    ch_printf(ch, "Target: %s%s%s  MinPos: %s%s%s  Slot: %s%d%s  Mana: %s%d%s  Beats: %s%d%s\n",
        OLC_COL_ENUM, get_enum_legacy_field(skill->target, olc_skill_target_names).c_str(), OLC_COL_RESET,
        OLC_COL_ENUM, get_enum_legacy_field(skill->minimum_position, olc_position_names).c_str(), OLC_COL_RESET,
        OLC_COL_INT, skill->slot, OLC_COL_RESET,
        OLC_COL_INT, skill->min_mana, OLC_COL_RESET,
        OLC_COL_INT, skill->beats, OLC_COL_RESET);
    ch_printf(ch, "Guild: %s%d%s  MinLevel: %s%d%s  Value: %s%d%s  Align: %s%d%s  Diff: %s%d%s  Part: %s%d%s\n",
        OLC_COL_INT, skill->guild, OLC_COL_RESET,
        OLC_COL_INT, skill->min_level, OLC_COL_RESET,
        OLC_COL_INT, skill->value, OLC_COL_RESET,
        OLC_COL_INT, skill->alignment, OLC_COL_RESET,
        OLC_COL_INT, static_cast<int>(skill->difficulty), OLC_COL_RESET,
        OLC_COL_INT, static_cast<int>(skill->participants), OLC_COL_RESET);
    ch_printf(ch, "Saves: %s%s%s  Dam: %s%s%s  Act: %s%s%s  Class: %s%s%s  Power: %s%s%s\n",
        OLC_COL_ENUM, get_enum_legacy_field(static_cast<unsigned char>(skill->saves), olc_skill_saves_names).c_str(), OLC_COL_RESET,
        OLC_COL_ENUM, get_enum_legacy_field(static_cast<int>(skill_packed_bits(skill, 0, 7U)), olc_skill_damage_names).c_str(), OLC_COL_RESET,
        OLC_COL_ENUM, get_enum_legacy_field(static_cast<int>(skill_packed_bits(skill, 3, 7U)), olc_skill_action_names).c_str(), OLC_COL_RESET,
        OLC_COL_ENUM, get_enum_legacy_field(static_cast<int>(skill_packed_bits(skill, 6, 7U)), olc_skill_class_names).c_str(), OLC_COL_RESET,
        OLC_COL_ENUM, get_enum_legacy_field(static_cast<int>(skill_packed_bits(skill, 9, 3U)), olc_skill_power_names).c_str(), OLC_COL_RESET);
    ch_printf(ch, "Flags: %s%s%s\n",
        OLC_COL_LIST, skill_flags_to_string(skill).c_str(), OLC_COL_RESET);
    ch_printf(ch, "Dammsg: %s%s%s  Wearoff: %s%s%s  Dice: %s%s%s\n",
        OLC_COL_STRING, (skill->noun_damage && skill->noun_damage[0]) ? skill->noun_damage : "(none)", OLC_COL_RESET,
        OLC_COL_STRING, (skill->msg_off && skill->msg_off[0]) ? skill->msg_off : "(none)", OLC_COL_RESET,
        OLC_COL_STRING, (skill->dice && skill->dice[0]) ? skill->dice : "(none)", OLC_COL_RESET);
    ch_printf(ch, "Affects: %s%s%s\n",
        OLC_COL_LIST, skill_affect_summary(skill).c_str(), OLC_COL_RESET);
}

void olc_show_command(CHAR_DATA *ch, CMDTYPE *cmd, bool show_help, int term_width)
{
    (void)show_help;
    (void)term_width;
    if (!ch || !cmd)
        return;

    ch_printf(ch, "%s[Command '%s']%s Code: %s%s%s\n",
        OLC_COL_HEADER,
        cmd->name ? cmd->name : "(none)",
        OLC_COL_RESET,
        OLC_COL_STRING,
        cmd->do_fun ? skill_name(cmd->do_fun) : "none",
        OLC_COL_RESET);
    ch_printf(ch, "Level: %s%d%s  Position: %s%s%s  Log: %s%s%s\n",
        OLC_COL_INT, cmd->level, OLC_COL_RESET,
        OLC_COL_ENUM, get_enum_legacy_field(cmd->position, olc_position_names).c_str(), OLC_COL_RESET,
        OLC_COL_ENUM, get_enum_legacy_field(cmd->log, olc_log_names).c_str(), OLC_COL_RESET);
    ch_printf(ch, "CommandGroups: %s%s%s\n",
        OLC_COL_LIST, get_flag_field(cmd->commandgroup, command_groups).c_str(), OLC_COL_RESET);
}

void olc_show_help_entry(CHAR_DATA *ch, HELP_DATA *help, bool show_help, int term_width)
{
    (void)show_help;
    (void)term_width;
    if (!ch || !help)
        return;

    ch_printf(ch, "%s[Help '%s']%s Level: %s%d%s\n",
        OLC_COL_HEADER,
        help->keyword ? help->keyword : "(none)",
        OLC_COL_RESET,
        OLC_COL_INT,
        help->level,
        OLC_COL_RESET);
    ch_printf(ch, "Text:\n%s%s%s\n",
        OLC_COL_STRING,
        (help->text && help->text[0]) ? help->text : "(empty)",
        OLC_COL_RESET);
}

// ---------------------------------------------------------------------------
// Revert Functions
// ---------------------------------------------------------------------------

bool olc_clan_edit_revert(CHAR_DATA *ch)
{
    return olc_generic_edit_revert<CLAN_DATA>(ch, OlcEditMode::CLAN_INLINE, "Clan");
}

bool olc_skill_edit_revert(CHAR_DATA *ch)
{
    return olc_generic_edit_revert<SKILLTYPE>(ch, OlcEditMode::SKILL_INLINE, "Skill");
}

bool olc_command_edit_revert(CHAR_DATA *ch)
{
    return olc_generic_edit_revert<CMDTYPE>(ch, OlcEditMode::COMMAND_INLINE, "Command");
}

bool olc_help_edit_revert(CHAR_DATA *ch)
{
    return olc_generic_edit_revert<HELP_DATA>(ch, OlcEditMode::HELP_INLINE, "Help entry");
}

// ---------------------------------------------------------------------------
// Entry Dispatch & DO_COMMANDS
// ---------------------------------------------------------------------------

bool olc_dispatch_sys_entry(CHAR_DATA *ch, const std::string &type, const std::string &rest)
{
    char buf[MSL] = {};

    if (type.size() >= 2 && olc_matches_word(type, "clan"))
    {
        if (!olc_can_use_command(ch, "cledit"))
        {
            send_to_char("You do not have permission to edit clans (cledit)\n", ch);
            return true;
        }
        if (rest.empty())
        {
            send_to_char("Usage: olc clan <clan name>\n", ch);
            return true;
        }
        snprintf(buf, sizeof(buf), "%s", rest.c_str());
        do_cledit(ch, buf);
        return true;
    }

    if (type.size() >= 2 && olc_matches_word(type, "skill"))
    {
        if (!olc_can_use_command(ch, "skedit"))
        {
            send_to_char("You do not have permission to edit skills (skedit)\n", ch);
            return true;
        }
        if (rest.empty())
        {
            send_to_char("Usage: olc skill <skill name|sn>\n", ch);
            return true;
        }
        snprintf(buf, sizeof(buf), "%s", rest.c_str());
        do_skedit(ch, buf);
        return true;
    }

    if ((type.size() >= 2 && olc_matches_word(type, "command")) || !str_cmp(type, "cmd"))
    {
        if (!olc_can_use_command(ch, "cmdedit"))
        {
            send_to_char("You do not have permission to edit commands (cmdedit)\n", ch);
            return true;
        }
        if (rest.empty())
        {
            send_to_char("Usage: olc command <command name>\n", ch);
            return true;
        }
        snprintf(buf, sizeof(buf), "%s", rest.c_str());
        do_cmdedit(ch, buf);
        return true;
    }

    if (olc_matches_word(type, "helpfile") || olc_matches_word(type, "help") || !str_cmp(type, "h"))
    {
        if (!olc_can_use_command(ch, "hlpedit"))
        {
            send_to_char("You do not have permission to edit help entries (hlpedit)\n", ch);
            return true;
        }
        if (rest.empty())
        {
            send_to_char("Usage: olc helpfile <keyword>\n", ch);
            return true;
        }
        snprintf(buf, sizeof(buf), "%s", rest.c_str());
        do_hlpedit(ch, buf);
        return true;
    }

    return false;
}

void do_cledit(CHAR_DATA *ch, char *argument)
{
    if (!ch || !ch->desc || ch->desc->closing || ch->desc->write_failed)
        return;

    if (olc_block_if_crafting_menu(ch))
        return;

    std::string argstr = trim_copy(argument ? argument : "");
    if (ch->desc->olc && ch->desc->olc->mode == OlcEditMode::CLAN_INLINE)
    {
        if (argstr.empty())
        {
            olc_clan_edit_help(ch);
            return;
        }
        do_olc(ch, argument);
        return;
    }

    if (argstr.empty())
    {
        send_to_char("Usage: cledit <clan name>\n", ch);
        return;
    }

    if (ch->desc->olc)
    {
        send_to_char("You are already editing something.\n", ch);
        return;
    }

    if (ch->substate == SUB_RESTRICTED || ch->editor != nullptr)
    {
        send_to_char("You cannot use this command from within another command.\n", ch);
        return;
    }

    GameContext *ctx = resolve_game_context(ch->game);
    std::string first;
    one_argument(argstr, first);

    CLAN_DATA *clan = find_clan_in_ctx(ctx, argstr);
    if (!clan && !first.empty())
        clan = find_clan_in_ctx(ctx, first);
    if (!clan)
    {
        send_to_char("No such clan.\n", ch);
        return;
    }

    if (olc_find_concurrent_editor(OlcEditMode::CLAN_INLINE, clan, ch))
    {
        send_to_char("Another builder is already editing that clan.\n", ch);
        return;
    }

    olc_start(ch, clan, get_clan_schema(), &clan_olc_ops);
    if (!ch->desc->olc)
        return;

    ch->desc->olc->mode = OlcEditMode::CLAN_INLINE;
    send_to_char("Clan inline editing mode enabled.\n", ch);
    send_to_char("To exit, type stop save/abort, or just save/abort.\n", ch);
    olc_show(ch, "", "");
}

void do_skedit(CHAR_DATA *ch, char *argument)
{
    if (!ch || !ch->desc || ch->desc->closing || ch->desc->write_failed)
        return;

    if (olc_block_if_crafting_menu(ch))
        return;

    std::string argstr = trim_copy(argument ? argument : "");
    if (ch->desc->olc && ch->desc->olc->mode == OlcEditMode::SKILL_INLINE)
    {
        if (argstr.empty())
        {
            olc_skill_edit_help(ch);
            return;
        }
        do_olc(ch, argument);
        return;
    }

    if (argstr.empty())
    {
        send_to_char("Usage: skedit <skill name|sn>\n", ch);
        return;
    }

    if (ch->desc->olc)
    {
        send_to_char("You are already editing something.\n", ch);
        return;
    }

    if (ch->substate == SUB_RESTRICTED || ch->editor != nullptr)
    {
        send_to_char("You cannot use this command from within another command.\n", ch);
        return;
    }

    GameContext *ctx = resolve_game_context(ch->game);
    std::string first;
    one_argument(argstr, first);

    SKILLTYPE *skill = find_skill_in_ctx(ctx, argstr);
    if (!skill && !first.empty())
        skill = find_skill_in_ctx(ctx, first);
    if (!skill)
    {
        send_to_char("Skill or spell not found.\n", ch);
        return;
    }

    if (olc_find_concurrent_editor(OlcEditMode::SKILL_INLINE, skill, ch))
    {
        send_to_char("Another builder is already editing that skill.\n", ch);
        return;
    }

    olc_start(ch, skill, get_skill_schema(), &skill_olc_ops);
    if (!ch->desc->olc)
        return;

    ch->desc->olc->mode = OlcEditMode::SKILL_INLINE;
    send_to_char("Skill inline editing mode enabled.\n", ch);
    send_to_char("To exit, type stop save/abort, or just save/abort.\n", ch);
    olc_show(ch, "", "");
}

void do_cmdedit(CHAR_DATA *ch, char *argument)
{
    if (!ch || !ch->desc || ch->desc->closing || ch->desc->write_failed)
        return;

    if (olc_block_if_crafting_menu(ch))
        return;

    std::string argstr = trim_copy(argument ? argument : "");
    if (ch->desc->olc && ch->desc->olc->mode == OlcEditMode::COMMAND_INLINE)
    {
        if (argstr.empty())
        {
            olc_command_edit_help(ch);
            return;
        }
        do_olc(ch, argument);
        return;
    }

    std::string arg1;
    one_argument(argstr, arg1);
    if (arg1.empty())
    {
        send_to_char("Usage: cmdedit <command name>\n", ch);
        return;
    }

    if (ch->desc->olc)
    {
        send_to_char("You are already editing something.\n", ch);
        return;
    }

    if (ch->substate == SUB_RESTRICTED || ch->editor != nullptr)
    {
        send_to_char("You cannot use this command from within another command.\n", ch);
        return;
    }

    GameContext *ctx = resolve_game_context(ch->game);
    CMDTYPE *cmd = find_command_in_ctx(ctx, arg1);
    if (!cmd)
    {
        send_to_char("Command not found.\n", ch);
        return;
    }

    if (cmd->level > get_trust(ch))
    {
        send_to_char("You cannot touch this command.\n", ch);
        return;
    }

    if (olc_find_concurrent_editor(OlcEditMode::COMMAND_INLINE, cmd, ch))
    {
        send_to_char("Another builder is already editing that command.\n", ch);
        return;
    }

    olc_start(ch, cmd, get_command_schema(), &command_olc_ops);
    if (!ch->desc->olc)
        return;

    ch->desc->olc->mode = OlcEditMode::COMMAND_INLINE;
    send_to_char("Command inline editing mode enabled.\n", ch);
    send_to_char("To exit, type stop save/abort, or just save/abort.\n", ch);
    olc_show(ch, "", "");
}

void do_hlpedit(CHAR_DATA *ch, char *argument)
{
    if (!ch || !ch->desc || ch->desc->closing || ch->desc->write_failed)
        return;

    if (olc_block_if_crafting_menu(ch))
        return;

    std::string argstr = trim_copy(argument ? argument : "");
    if (ch->desc->olc && ch->desc->olc->mode == OlcEditMode::HELP_INLINE)
    {
        if (argstr.empty())
        {
            olc_help_edit_help(ch);
            return;
        }
        do_olc(ch, argument);
        return;
    }

    if (argstr.empty())
    {
        send_to_char("Usage: hlpedit <keyword>\n", ch);
        return;
    }

    if (ch->desc->olc)
    {
        send_to_char("You are already editing something.\n", ch);
        return;
    }

    if (ch->substate == SUB_RESTRICTED || ch->editor != nullptr)
    {
        send_to_char("You cannot use this command from within another command.\n", ch);
        return;
    }

    smash_tilde(argstr);
    if (argstr.empty())
    {
        send_to_char("Usage: hlpedit <keyword>\n", ch);
        return;
    }

    GameContext *ctx = resolve_game_context(ch->game);
    HELP_DATA *pHelp = get_help(ch, argstr);
    bool created = false;
    if (!pHelp)
    {
        CREATE(pHelp, HELP_DATA, 1);
        pHelp->game = ctx;
        pHelp->keyword = str_dup(strupper(argstr));
        pHelp->text = str_dup("");
        pHelp->level = get_trust(ch);
        add_help(pHelp);
        created = true;
    }

    if (olc_find_concurrent_editor(OlcEditMode::HELP_INLINE, pHelp, ch))
    {
        send_to_char("Another builder is already editing that help entry.\n", ch);
        return;
    }

    olc_start(ch, pHelp, get_help_schema(), &help_olc_ops);
    if (!ch->desc->olc)
        return;

    ch->desc->olc->mode = OlcEditMode::HELP_INLINE;
    if (created)
        ch_printf(ch, "Created new help entry '%s' (level %d).\n", pHelp->keyword, pHelp->level);
    send_to_char("Help inline editing mode enabled.\n", ch);
    send_to_char("To exit, type stop save/abort, or just save/abort.\n", ch);
    olc_show(ch, "", "");
}
