/***************************************************************************
 *                                 SWRIP                                   *
 *-------------------------------------------------------------------------*
 * Wave M7.2: World/Space OLC2 Editors (Area, Reset, MUDProg, Planet, Ship)*
 ***************************************************************************/

#include <climits>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "mud.h"
#include "olc.h"

/* External declarations not exposed in mud.h */
extern int top_reset;
extern bool can_medit(CHAR_DATA* ch, MOB_INDEX_DATA* mob);
extern bool can_oedit(CHAR_DATA* ch, OBJ_INDEX_DATA* obj);

namespace
{

/* -------------------------------------------------------------------------
 * Shared helpers
 * ------------------------------------------------------------------------- */

template <typename T, const OlcSchema<T>* (*SchemaFn)()>
void olc_world_show(CHAR_DATA* ch, OlcSession* sess, const std::string& field, const std::string& value, int term_width)
{
    olc_show_typed(ch, sess, olc_session_working_as<T>(sess), SchemaFn(), field, value, term_width);
}

template <typename T, const OlcSchema<T>* (*SchemaFn)()>
void olc_world_show_help(CHAR_DATA* ch, const std::string& field)
{
    olc_show_help_typed(ch, SchemaFn(), field);
}

template <typename T, const OlcSchema<T>* (*SchemaFn)()>
void olc_world_set_field(CHAR_DATA* ch, OlcSession* sess, const std::string& field, const std::string& value)
{
    std::string sanitized = value;
    smash_tilde(sanitized);
    olc_set_typed(ch, sess, olc_session_working_as<T>(sess), SchemaFn(), field, sanitized);
}

template <typename T, const OlcSchema<T>* (*SchemaFn)()>
bool olc_world_is_field_name(const std::string& cmd)
{
    return olc_schema_has_field_name(SchemaFn(), cmd);
}

template <typename T, const OlcSchema<T>* (*SchemaFn)()>
bool olc_world_finish_editor(CHAR_DATA* ch, OlcSession* sess)
{
    return olc_finish_editor_substate_typed(ch, sess, SchemaFn(), olc_session_working_as<T>(sess));
}

template <typename T, void (*ShowFn)(CHAR_DATA*, T*, bool, int)>
void olc_world_custom_show_full(CHAR_DATA* ch, void* working_copy, bool show_help, int term_width)
{
    ShowFn(ch, static_cast<T*>(working_copy), show_help, term_width);
}

template <typename T>
bool olc_world_start_session(
    CHAR_DATA* ch,
    T* target,
    const OlcSchema<T>* schema,
    const OlcOps* ops,
    OlcEditMode mode,
    const char* label,
    const char* concurrent_msg,
    OlcOwnerKind owner_kind = OlcOwnerKind::NONE,
    void* owner_ptr = nullptr)
{
    if (!ch || !ch->desc || ch->desc->closing || ch->desc->write_failed)
        return false;

    if (ch->desc->olc)
    {
        send_to_char("You are already editing something.\n", ch);
        return false;
    }

    if (ch->substate == SUB_RESTRICTED || ch->editor != nullptr)
    {
        send_to_char("You cannot use this command from within another command.\n", ch);
        return false;
    }

    if (olc_find_concurrent_editor(mode, target, ch))
    {
        send_to_char(concurrent_msg, ch);
        return false;
    }

    olc_start(ch, target, schema, ops);
    if (!ch->desc->olc)
        return false;

    ch->desc->olc->mode = mode;
    ch->desc->olc->owner_kind = owner_kind;
    ch->desc->olc->owner_ptr = owner_ptr;

    ch_printf(ch, "%s inline editing mode enabled.\n", label);
    send_to_char("To exit, type stop save/abort, or just save/abort.\n", ch);
    olc_show(ch, "", "");
    return true;
}

bool olc_world_is_build_area(GameContext* ctx, const AREA_DATA* area)
{
    if (!ctx || !area)
        return false;

    for (const AREA_DATA* cur = ctx->first_build; cur; cur = cur->next)
    {
        if (cur == area)
            return true;
    }
    return false;
}

bool olc_world_area_exists(GameContext* ctx, const AREA_DATA* area)
{
    if (!ctx || !area)
        return false;

    for (const AREA_DATA* cur = ctx->first_area; cur; cur = cur->next)
    {
        if (cur == area)
            return true;
    }
    return olc_world_is_build_area(ctx, area);
}

AREA_DATA* olc_world_find_area(CHAR_DATA* ch, const std::string& arg)
{
    if (!ch)
        return nullptr;

    if (!str_cmp(arg, "here"))
        return ch->in_room ? ch->in_room->area : nullptr;

    GameContext* ctx = resolve_game_context(ch->game);

    for (AREA_DATA* a = ctx->first_area; a; a = a->next)
    {
        if ((a->filename && !str_cmp(a->filename, arg)) || (a->name && !str_cmp(a->name, arg)))
            return a;
    }
    for (AREA_DATA* a = ctx->first_build; a; a = a->next)
    {
        if ((a->filename && !str_cmp(a->filename, arg)) || (a->name && !str_cmp(a->name, arg)))
            return a;
    }
    for (AREA_DATA* a = ctx->first_area; a; a = a->next)
    {
        if ((a->filename && !str_prefix(arg, a->filename)) || (a->name && is_name(arg, a->name)))
            return a;
    }
    for (AREA_DATA* a = ctx->first_build; a; a = a->next)
    {
        if ((a->filename && !str_prefix(arg, a->filename)) || (a->name && is_name(arg, a->name)))
            return a;
    }

    return nullptr;
}

bool olc_world_can_edit_area(CHAR_DATA* ch, const AREA_DATA* area)
{
    if (!ch || !area || IS_NPC(ch))
        return false;

    if (get_trust(ch) >= LEVEL_GOD)
        return true;

    if (ch->pcdata && ch->pcdata->area == area)
        return true;

    if (ch->pcdata && area->filename && is_name(area->filename, ch->pcdata->bestowments))
        return true;

    return false;
}

void olc_world_fold_area(CHAR_DATA* ch, AREA_DATA* area)
{
    if (!ch || !area || !area->filename || area->filename[0] == '\0')
        return;

    if (!str_cmp(area->filename, "help.are"))
    {
        send_to_char("help.are cannot be folded via area OLC; use hset save.\n", ch);
        return;
    }

    GameContext* ctx = resolve_game_context(ch->game);
    if (!olc_world_area_exists(ctx, area))
        return;

    std::string target_path = olc_world_is_build_area(ctx, area)
        ? (std::string(BUILD_DIR) + area->filename)
        : std::string(area->filename);

    if (fold_area(area, target_path, false))
        ch_printf(ch, "Area '%s' saved to disk.\n", area->filename);
    else
        ch_printf(ch, "Warning: failed to fold area '%s' to disk.\n", area->filename);
}

bool olc_world_valid_filename(const std::string& name)
{
    if (name.empty() || name.size() > 128)
        return false;
    if (!std::isalnum(static_cast<unsigned char>(name.front())))
        return false;
    if (name.find("..") != std::string::npos)
        return false;
    return name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-") == std::string::npos;
}

/* -------------------------------------------------------------------------
 * 1. AREA_INLINE (do_aedit / olc area)
 * ------------------------------------------------------------------------- */

const flag_name area_flag_names[] =
{
    { AFLAG_NOPKILL, "nopkill" },
    { AFLAG_NOQUEST, "noquest" },
    { AFLAG_CHANGED, "changed" },
    { static_cast<size_t>(-1), nullptr }
};

void olc_area_edit_help(CHAR_DATA* ch)
{
    send_to_char("Area Editor Commands:\n", ch);
    send_to_char("  show [field]        - show area summary or field\n", ch);
    send_to_char("  help [field]        - show fields or field help\n", ch);
    send_to_char("  <field> <value>     - set an area field\n", ch);
    send_to_char("  commit / revert     - commit or revert pending changes\n", ch);
    send_to_char("  save / stop save    - commit, fold area, and exit\n", ch);
    send_to_char("  abort / stop abort  - discard pending changes and exit\n", ch);
}

void* area_olc_clone(const void* src)
{
    const AREA_DATA* s = static_cast<const AREA_DATA*>(src);
    if (!s)
        return nullptr;

    AREA_DATA* dst = nullptr;
    CREATE(dst, AREA_DATA, 1);

    dst->game = s->game;
    dst->planet = s->planet;
    dst->name = s->name ? str_dup(s->name) : nullptr;
    dst->filename = s->filename ? str_dup(s->filename) : nullptr;
    dst->author = s->author ? STRALLOC(s->author) : nullptr;
    dst->resetmsg = s->resetmsg ? str_dup(s->resetmsg) : nullptr;
    dst->flags = s->flags;
    dst->status = s->status;
    dst->age = s->age;
    dst->nplayer = s->nplayer;
    dst->reset_frequency = s->reset_frequency;
    dst->low_r_vnum = s->low_r_vnum;
    dst->hi_r_vnum = s->hi_r_vnum;
    dst->low_o_vnum = s->low_o_vnum;
    dst->hi_o_vnum = s->hi_o_vnum;
    dst->low_m_vnum = s->low_m_vnum;
    dst->hi_m_vnum = s->hi_m_vnum;
    dst->low_soft_range = s->low_soft_range;
    dst->hi_soft_range = s->hi_soft_range;
    dst->low_hard_range = s->low_hard_range;
    dst->hi_hard_range = s->hi_hard_range;
    dst->max_players = s->max_players;
    dst->mkills = s->mkills;
    dst->mdeaths = s->mdeaths;
    dst->pkills = s->pkills;
    dst->pdeaths = s->pdeaths;
    dst->gold_looted = s->gold_looted;
    dst->illegal_pk = s->illegal_pk;
    dst->high_economy = s->high_economy;
    dst->low_economy = s->low_economy;

    return dst;
}

void area_olc_free_clone(void* obj)
{
    AREA_DATA* area = static_cast<AREA_DATA*>(obj);
    if (!area)
        return;

    if (area->name)
        STR_DISPOSE(area->name);
    if (area->filename)
        STR_DISPOSE(area->filename);
    if (area->author)
        STRFREE(area->author);
    if (area->resetmsg)
        STR_DISPOSE(area->resetmsg);

    DISPOSE(area);
}

void area_olc_apply_changes(void* original, void* working)
{
    AREA_DATA* dst = static_cast<AREA_DATA*>(original);
    const AREA_DATA* src = static_cast<const AREA_DATA*>(working);
    if (!dst || !src)
        return;

    if (dst->name)
        STR_DISPOSE(dst->name);
    dst->name = src->name ? str_dup(src->name) : nullptr;

    if (dst->author)
        STRFREE(dst->author);
    dst->author = src->author ? STRALLOC(src->author) : nullptr;

    if (dst->resetmsg)
        STR_DISPOSE(dst->resetmsg);
    dst->resetmsg = src->resetmsg ? str_dup(src->resetmsg) : nullptr;

    dst->flags = src->flags;
    dst->reset_frequency = src->reset_frequency;
    dst->low_r_vnum = src->low_r_vnum;
    dst->hi_r_vnum = src->hi_r_vnum;
    dst->low_o_vnum = src->low_o_vnum;
    dst->hi_o_vnum = src->hi_o_vnum;
    dst->low_m_vnum = src->low_m_vnum;
    dst->hi_m_vnum = src->hi_m_vnum;
    dst->low_soft_range = src->low_soft_range;
    dst->hi_soft_range = src->hi_soft_range;
    dst->low_hard_range = src->low_hard_range;
    dst->hi_hard_range = src->hi_hard_range;
    dst->high_economy = src->high_economy;
    dst->low_economy = src->low_economy;

    if (dst->planet != src->planet)
    {
        PLANET_DATA* old_planet = dst->planet;
        if (old_planet)
        {
            UNLINK(dst, old_planet->first_area, old_planet->last_area, next_on_planet, prev_on_planet);
            save_planet(old_planet);
        }
        dst->planet = src->planet;
        if (dst->planet)
        {
            LINK(dst, dst->planet->first_area, dst->planet->last_area, next_on_planet, prev_on_planet);
            save_planet(dst->planet);
        }
    }
}

void area_olc_save(CHAR_DATA* ch, void* original)
{
    olc_world_fold_area(ch, static_cast<AREA_DATA*>(original));
}

bool area_olc_inline_interpret(CHAR_DATA* ch, const std::string& command, const std::string& argument)
{
    return olc_generic_inline_interpret(ch, OlcEditMode::AREA_INLINE, get_area_schema(), command, argument, olc_area_edit_help);
}

const OlcOps area_olc_ops =
{
    area_olc_clone,
    area_olc_free_clone,
    area_olc_apply_changes,
    area_olc_save,
    nullptr,
    nullptr,
    area_olc_inline_interpret,
    OlcInterpretStage::EARLY,
    olc_world_show<AREA_DATA, get_area_schema>,
    olc_world_show_help<AREA_DATA, get_area_schema>,
    olc_world_set_field<AREA_DATA, get_area_schema>,
    olc_area_edit_revert,
    olc_world_is_field_name<AREA_DATA, get_area_schema>,
    olc_world_finish_editor<AREA_DATA, get_area_schema>,
    olc_world_custom_show_full<AREA_DATA, olc_show_area>
};

/* -------------------------------------------------------------------------
 * 2. RESET_INLINE (do_rsedit / olc reset)
 * ------------------------------------------------------------------------- */

void olc_reset_edit_help(CHAR_DATA* ch)
{
    send_to_char("Reset Editor Commands:\n", ch);
    send_to_char("  show [field]        - show reset summary or field\n", ch);
    send_to_char("  help [field]        - show fields or field help\n", ch);
    send_to_char("  <field> <value>     - set command, extra, arg1, arg2, or arg3\n", ch);
    send_to_char("  commit / revert     - commit or revert pending changes\n", ch);
    send_to_char("  save / stop save    - commit, fold area, and exit\n", ch);
    send_to_char("  abort / stop abort  - discard pending changes and exit\n", ch);
}

bool olc_parse_reset_command(const std::string& value, char& out)
{
    if (value.empty())
        return false;

    if (value.size() == 1)
    {
        char c = static_cast<char>(std::toupper(static_cast<unsigned char>(value[0])));
        switch (c)
        {
            case 'M':
            case 'O':
            case 'P':
            case 'G':
            case 'E':
            case 'D':
            case 'R':
            case 'T':
            case 'H':
            case 'B':
                out = c;
                return true;
            default:
                return false;
        }
    }

    if (!str_cmp(value, "mob"))   { out = 'M'; return true; }
    if (!str_cmp(value, "obj"))   { out = 'O'; return true; }
    if (!str_cmp(value, "put"))   { out = 'P'; return true; }
    if (!str_cmp(value, "give"))  { out = 'G'; return true; }
    if (!str_cmp(value, "equip")) { out = 'E'; return true; }
    if (!str_cmp(value, "door"))  { out = 'D'; return true; }
    if (!str_cmp(value, "rand"))  { out = 'R'; return true; }
    if (!str_cmp(value, "trap"))  { out = 'T'; return true; }
    if (!str_cmp(value, "hide"))  { out = 'H'; return true; }
    if (!str_cmp(value, "bit"))   { out = 'B'; return true; }

    return false;
}

void* reset_olc_clone(const void* src)
{
    const RESET_DATA* s = static_cast<const RESET_DATA*>(src);
    if (!s)
        return nullptr;

    RESET_DATA* dst = nullptr;
    CREATE(dst, RESET_DATA, 1);
    dst->game = s->game;
    dst->command = s->command;
    dst->extra = s->extra;
    dst->arg1 = s->arg1;
    dst->arg2 = s->arg2;
    dst->arg3 = s->arg3;
    return dst;
}

void reset_olc_free_clone(void* obj)
{
    RESET_DATA* reset = static_cast<RESET_DATA*>(obj);
    if (!reset)
        return;

    DISPOSE(reset);
}

void reset_olc_apply_changes(void* original, void* working)
{
    RESET_DATA* dst = static_cast<RESET_DATA*>(original);
    const RESET_DATA* src = static_cast<const RESET_DATA*>(working);
    if (!dst || !src)
        return;

    dst->command = src->command;
    dst->extra = src->extra;
    dst->arg1 = src->arg1;
    dst->arg2 = src->arg2;
    dst->arg3 = src->arg3;
}

void reset_olc_save(CHAR_DATA* ch, void* /*original*/)
{
    if (!ch || !ch->desc || !ch->desc->olc)
        return;

    OlcSession* sess = ch->desc->olc;
    if (sess->owner_kind == OlcOwnerKind::AREA && sess->owner_ptr)
        olc_world_fold_area(ch, static_cast<AREA_DATA*>(sess->owner_ptr));
}

bool reset_olc_inline_interpret(CHAR_DATA* ch, const std::string& command, const std::string& argument)
{
    return olc_generic_inline_interpret(ch, OlcEditMode::RESET_INLINE, get_reset_schema(), command, argument, olc_reset_edit_help);
}

const OlcOps reset_olc_ops =
{
    reset_olc_clone,
    reset_olc_free_clone,
    reset_olc_apply_changes,
    reset_olc_save,
    nullptr,
    nullptr,
    reset_olc_inline_interpret,
    OlcInterpretStage::EARLY,
    olc_world_show<RESET_DATA, get_reset_schema>,
    olc_world_show_help<RESET_DATA, get_reset_schema>,
    olc_world_set_field<RESET_DATA, get_reset_schema>,
    olc_reset_edit_revert,
    olc_world_is_field_name<RESET_DATA, get_reset_schema>,
    olc_world_finish_editor<RESET_DATA, get_reset_schema>,
    olc_world_custom_show_full<RESET_DATA, olc_show_reset>
};

/* -------------------------------------------------------------------------
 * 3. MUDPROG_INLINE (do_progedit / olc mudprog)
 * ------------------------------------------------------------------------- */

const flag_name mudprog_type_names[] =
{
    { 0,  "act" },
    { 1,  "speech" },
    { 2,  "rand" },
    { 3,  "fight" },
    { 4,  "death" },
    { 5,  "hitprcnt" },
    { 6,  "entry" },
    { 7,  "greet" },
    { 8,  "allgreet" },
    { 9,  "give" },
    { 10, "bribe" },
    { 11, "hour" },
    { 12, "time" },
    { 13, "wear" },
    { 14, "remove" },
    { 15, "sac" },
    { 16, "look" },
    { 17, "exa" },
    { 18, "zap" },
    { 19, "get" },
    { 20, "drop" },
    { 21, "damage" },
    { 22, "repair" },
    { 25, "pull" },
    { 26, "push" },
    { 27, "sleep" },
    { 28, "rest" },
    { 29, "leave" },
    { 30, "script" },
    { 31, "use" },
    { static_cast<size_t>(-1), nullptr }
};

void olc_mudprog_edit_help(CHAR_DATA* ch)
{
    send_to_char("MUDProg Editor Commands:\n", ch);
    send_to_char("  show [field]        - show program summary or field\n", ch);
    send_to_char("  help [field]        - show fields or field help\n", ch);
    send_to_char("  <field> <value>     - set type, resetdelay, triggered, arglist\n", ch);
    send_to_char("  comlist             - open text editor for program body\n", ch);
    send_to_char("  commit / revert     - commit or revert pending changes\n", ch);
    send_to_char("  save / stop save    - commit, sync progtypes, fold area, and exit\n", ch);
    send_to_char("  abort / stop abort  - discard pending changes and exit\n", ch);
}

bool olc_parse_mprog_type(const std::string& input, int& out_mask)
{
    if (input.empty())
        return false;

    int bit = get_mpflag(input);
    if (bit >= 0 && bit < 32)
    {
        out_mask = static_cast<int>(1U << bit);
        return true;
    }

    int named = mprog_name_to_type(const_cast<char*>(input.c_str()));
    if (named != ERROR_PROG && named != IN_FILE_PROG)
    {
        out_mask = named;
        return true;
    }

    return false;
}

std::string olc_format_mprog_type(int mask)
{
    if (mask == IN_FILE_PROG)
        return "in_file_prog";

    uint32_t u = static_cast<uint32_t>(mask);
    for (size_t i = 0; mudprog_type_names[i].name != nullptr; ++i)
    {
        if (u == (1U << mudprog_type_names[i].bit))
            return mudprog_type_names[i].name;
    }

    const char* name = mprog_type_to_name(u);
    return name ? name : "unknown";
}

void olc_mudprog_sync_owner(OlcSession* sess, AREA_DATA*& out_area)
{
    out_area = nullptr;
    if (!sess || !sess->owner_ptr)
        return;

    switch (sess->owner_kind)
    {
        case OlcOwnerKind::MOB_INDEX:
        {
            MOB_INDEX_DATA* mob = static_cast<MOB_INDEX_DATA*>(sess->owner_ptr);
            mob->progtypes = 0;
            for (MPROG_DATA* p = mob->mudprogs; p; p = p->next)
                mob->progtypes |= p->type;
            out_area = mob->area;
            break;
        }
        case OlcOwnerKind::OBJ_INDEX:
        {
            OBJ_INDEX_DATA* obj = static_cast<OBJ_INDEX_DATA*>(sess->owner_ptr);
            obj->progtypes = 0;
            for (MPROG_DATA* p = obj->mudprogs; p; p = p->next)
                obj->progtypes |= p->type;
            out_area = obj->area;
            break;
        }
        case OlcOwnerKind::ROOM_INDEX:
        {
            ROOM_INDEX_DATA* room = static_cast<ROOM_INDEX_DATA*>(sess->owner_ptr);
            room->progtypes = 0;
            for (MPROG_DATA* p = room->mudprogs; p; p = p->next)
                room->progtypes |= p->type;
            out_area = room->area;
            break;
        }
        default:
            break;
    }
}

void* mudprog_olc_clone(const void* src)
{
    const MPROG_DATA* s = static_cast<const MPROG_DATA*>(src);
    if (!s)
        return nullptr;

    MPROG_DATA* dst = nullptr;
    CREATE(dst, MPROG_DATA, 1);
    dst->type = s->type;
    dst->triggered = s->triggered;
    dst->resetdelay = s->resetdelay;
    dst->arglist = s->arglist ? STRALLOC(s->arglist) : STRALLOC("");
    dst->comlist = s->comlist ? STRALLOC(s->comlist) : STRALLOC("");
    dst->next = nullptr;
    return dst;
}

void mudprog_olc_free_clone(void* obj)
{
    MPROG_DATA* mp = static_cast<MPROG_DATA*>(obj);
    if (!mp)
        return;

    if (mp->arglist)
        STRFREE(mp->arglist);
    if (mp->comlist)
        STRFREE(mp->comlist);
    DISPOSE(mp);
}

void mudprog_olc_apply_changes(void* original, void* working)
{
    MPROG_DATA* dst = static_cast<MPROG_DATA*>(original);
    const MPROG_DATA* src = static_cast<const MPROG_DATA*>(working);
    if (!dst || !src)
        return;

    dst->type = src->type;
    dst->triggered = src->triggered;
    dst->resetdelay = src->resetdelay;

    if (dst->arglist)
        STRFREE(dst->arglist);
    dst->arglist = src->arglist ? STRALLOC(src->arglist) : STRALLOC("");

    if (dst->comlist)
        STRFREE(dst->comlist);
    dst->comlist = src->comlist ? STRALLOC(src->comlist) : STRALLOC("");
}

void mudprog_olc_after_commit(CHAR_DATA* ch, void* /*original*/, void* /*working*/)
{
    if (!ch || !ch->desc || !ch->desc->olc)
        return;

    AREA_DATA* area = nullptr;
    olc_mudprog_sync_owner(ch->desc->olc, area);
}

void mudprog_olc_save(CHAR_DATA* ch, void* /*original*/)
{
    if (!ch || !ch->desc || !ch->desc->olc)
        return;

    AREA_DATA* area = nullptr;
    olc_mudprog_sync_owner(ch->desc->olc, area);
    if (area)
        olc_world_fold_area(ch, area);
}

bool mudprog_olc_inline_interpret(CHAR_DATA* ch, const std::string& command, const std::string& argument)
{
    return olc_generic_inline_interpret(ch, OlcEditMode::MUDPROG_INLINE, get_mudprog_schema(), command, argument, olc_mudprog_edit_help);
}

const OlcOps mudprog_olc_ops =
{
    mudprog_olc_clone,
    mudprog_olc_free_clone,
    mudprog_olc_apply_changes,
    mudprog_olc_save,
    mudprog_olc_after_commit,
    nullptr,
    mudprog_olc_inline_interpret,
    OlcInterpretStage::EARLY,
    olc_world_show<MPROG_DATA, get_mudprog_schema>,
    olc_world_show_help<MPROG_DATA, get_mudprog_schema>,
    olc_world_set_field<MPROG_DATA, get_mudprog_schema>,
    olc_mudprog_edit_revert,
    olc_world_is_field_name<MPROG_DATA, get_mudprog_schema>,
    olc_world_finish_editor<MPROG_DATA, get_mudprog_schema>,
    olc_world_custom_show_full<MPROG_DATA, olc_show_mudprog>
};

/* -------------------------------------------------------------------------
 * 4. PLANET_INLINE (do_pedit / olc planet)
 * ------------------------------------------------------------------------- */

const flag_name planet_attr_flag_names[] =
{
    { 0, "nocapture" },
    { static_cast<size_t>(-1), nullptr }
};

std::unordered_map<const PLANET_DATA*, PLANET_DATA*> s_planet_clone_originals;

void olc_planet_edit_help(CHAR_DATA* ch)
{
    send_to_char("Planet Editor Commands:\n", ch);
    send_to_char("  show [field]        - show planet summary or field\n", ch);
    send_to_char("  help [field]        - show fields or field help\n", ch);
    send_to_char("  <field> <value>     - set a planet field\n", ch);
    send_to_char("  commit / revert     - commit or revert pending changes\n", ch);
    send_to_char("  save / stop save    - commit, save planet file, and exit\n", ch);
    send_to_char("  abort / stop abort  - discard pending changes and exit\n", ch);
}

PLANET_DATA* olc_world_find_planet(CHAR_DATA* ch, const std::string& arg)
{
    if (!ch)
        return nullptr;

    if (!str_cmp(arg, "here"))
        return (ch->in_room && ch->in_room->area) ? ch->in_room->area->planet : nullptr;

    PLANET_DATA* exact = get_planet(arg);
    if (exact)
        return exact;

    GameContext* ctx = resolve_game_context(ch->game);
    for (PLANET_DATA* p = ctx->first_planet; p; p = p->next)
    {
        if (p->name && !str_prefix(arg, p->name))
            return p;
    }

    return nullptr;
}

void* planet_olc_clone(const void* src)
{
    const PLANET_DATA* s = static_cast<const PLANET_DATA*>(src);
    if (!s)
        return nullptr;

    PLANET_DATA* dst = nullptr;
    CREATE(dst, PLANET_DATA, 1);

    dst->game = s->game;
    dst->spaceobject = s->spaceobject;
    dst->governed_by = s->governed_by;
    dst->name = s->name ? STRALLOC(s->name) : STRALLOC("");
    dst->filename = s->filename ? str_dup(s->filename) : nullptr;
    dst->base_value = s->base_value;
    dst->population = s->population;
    dst->flags = s->flags;
    dst->pop_support = s->pop_support;

    auto orig_it = s_planet_clone_originals.find(s);
    s_planet_clone_originals[dst] = (orig_it != s_planet_clone_originals.end())
        ? orig_it->second
        : const_cast<PLANET_DATA*>(s);

    return dst;
}

void planet_olc_free_clone(void* obj)
{
    PLANET_DATA* planet = static_cast<PLANET_DATA*>(obj);
    if (!planet)
        return;

    s_planet_clone_originals.erase(planet);

    if (planet->name)
        STRFREE(planet->name);
    if (planet->filename)
        STR_DISPOSE(planet->filename);
    DISPOSE(planet);
}

void planet_olc_apply_changes(void* original, void* working)
{
    PLANET_DATA* dst = static_cast<PLANET_DATA*>(original);
    const PLANET_DATA* src = static_cast<const PLANET_DATA*>(working);
    if (!dst || !src)
        return;

    if (dst->name)
        STRFREE(dst->name);
    dst->name = src->name ? STRALLOC(src->name) : STRALLOC("");

    dst->base_value = src->base_value;
    dst->population = src->population;
    dst->flags = src->flags;
    dst->pop_support = src->pop_support;
    dst->governed_by = src->governed_by;

    if (dst->spaceobject != src->spaceobject)
    {
        if (dst->spaceobject && dst->spaceobject->planet == dst)
            dst->spaceobject->planet = nullptr;
        dst->spaceobject = src->spaceobject;
        if (dst->spaceobject)
            dst->spaceobject->planet = dst;
    }
}

void planet_olc_save(CHAR_DATA* ch, void* original)
{
    PLANET_DATA* planet = static_cast<PLANET_DATA*>(original);
    if (!ch || !planet)
        return;

    save_planet(planet);
    ch_printf(ch, "Planet '%s' saved.\n", planet->name ? planet->name : "(unnamed)");
}

bool planet_olc_inline_interpret(CHAR_DATA* ch, const std::string& command, const std::string& argument)
{
    return olc_generic_inline_interpret(ch, OlcEditMode::PLANET_INLINE, get_planet_schema(), command, argument, olc_planet_edit_help);
}

const OlcOps planet_olc_ops =
{
    planet_olc_clone,
    planet_olc_free_clone,
    planet_olc_apply_changes,
    planet_olc_save,
    nullptr,
    nullptr,
    planet_olc_inline_interpret,
    OlcInterpretStage::EARLY,
    olc_world_show<PLANET_DATA, get_planet_schema>,
    olc_world_show_help<PLANET_DATA, get_planet_schema>,
    olc_world_set_field<PLANET_DATA, get_planet_schema>,
    olc_planet_edit_revert,
    olc_world_is_field_name<PLANET_DATA, get_planet_schema>,
    olc_world_finish_editor<PLANET_DATA, get_planet_schema>,
    olc_world_custom_show_full<PLANET_DATA, olc_show_planet>
};

/* -------------------------------------------------------------------------
 * 5. SHIP_INLINE (do_shedit / olc ship)
 * ------------------------------------------------------------------------- */

const flag_name ship_type_names[] =
{
    { SHIP_CIVILIAN, "civilian" },
    { SHIP_REBEL,    "rebel" },
    { SHIP_IMPERIAL, "imperial" },
    { MOB_SHIP,      "mob" },
    { static_cast<size_t>(-1), nullptr }
};

const flag_name ship_class_names[] =
{
    { FIGHTER_SHIP,  "fighter" },
    { MIDSIZE_SHIP,  "midsize" },
    { CAPITAL_SHIP,  "capital" },
    { SHIP_PLATFORM, "platform" },
    { CLOUD_CAR,     "cloudcar" },
    { OCEAN_SHIP,    "ocean" },
    { LAND_SPEEDER,  "speeder" },
    { WHEELED,       "wheeled" },
    { LAND_CRAWLER,  "crawler" },
    { WALKER,        "walker" },
    { SHIP_TRAINER,  "trainer" },
    { SHIP_DEBRIS,   "debris" },
    { static_cast<size_t>(-1), nullptr }
};

std::unordered_map<const SHIP_DATA*, std::pair<int, int>> s_ship_room_ranges;

int olc_ship_get_room_first(SHIP_DATA* ship)
{
    if (!ship)
        return 0;
    auto it = s_ship_room_ranges.find(ship);
    return (it != s_ship_room_ranges.end()) ? it->second.first : ship->get_firstroom();
}

int olc_ship_get_room_last(SHIP_DATA* ship)
{
    if (!ship)
        return 0;
    auto it = s_ship_room_ranges.find(ship);
    return (it != s_ship_room_ranges.end()) ? it->second.second : ship->get_lastroom();
}

bool olc_ship_room_in_range(SHIP_DATA* ship, int vnum)
{
    if (!ship || !get_room_index(vnum))
        return false;
    int first = olc_ship_get_room_first(ship);
    int last = olc_ship_get_room_last(ship);
    if (first > 0 && last >= first)
        return (vnum >= first && vnum <= last);
    return true;
}

void olc_ship_edit_help(CHAR_DATA* ch)
{
    send_to_char("Ship Editor Commands:\n", ch);
    send_to_char("  show [field]        - show ship summary or field\n", ch);
    send_to_char("  help [field]        - show fields or field help\n", ch);
    send_to_char("  <field> <value>     - set a ship field\n", ch);
    send_to_char("  description         - open text editor for ship description\n", ch);
    send_to_char("  commit / revert     - commit or revert pending changes\n", ch);
    send_to_char("  save / stop save    - commit, save ship file, and exit\n", ch);
    send_to_char("  abort / stop abort  - discard pending changes and exit\n", ch);
}

void* ship_olc_clone(const void* src)
{
    SHIP_DATA* s = const_cast<SHIP_DATA*>(static_cast<const SHIP_DATA*>(src));
    if (!s)
        return nullptr;

    SHIP_DATA* dst = nullptr;
    CREATE(dst, SHIP_DATA, 1);

    dst->game = s->game;
    dst->filename = s->filename ? str_dup(s->filename) : nullptr;
    dst->name = s->name ? STRALLOC(s->name) : STRALLOC("");
    dst->personalname = s->personalname ? STRALLOC(s->personalname) : STRALLOC("");
    dst->home = s->home ? STRALLOC(s->home) : STRALLOC("");
    dst->description = s->description ? STRALLOC(s->description) : STRALLOC("");
    dst->owner = s->owner ? STRALLOC(s->owner) : STRALLOC("");
    dst->pilot = s->pilot ? STRALLOC(s->pilot) : STRALLOC("");
    dst->copilot = s->copilot ? STRALLOC(s->copilot) : STRALLOC("");
    dst->dest = s->dest ? STRALLOC(s->dest) : STRALLOC("");
    dst->templatestring = s->templatestring ? STRALLOC(s->templatestring) : STRALLOC("");

    dst->type = s->type;
    dst->shipclass = s->shipclass;
    dst->comm = s->comm;
    dst->sensor = s->sensor;
    dst->astro_array = s->astro_array;
    dst->hyperspeed = s->hyperspeed;
    dst->realspeed = s->realspeed;
    dst->lasers = s->lasers;
    dst->ions = s->ions;
    dst->tractorbeam = s->tractorbeam;
    dst->manuever = s->manuever;
    dst->dockingports = s->dockingports;
    dst->guard = s->guard;
    dst->missiles = s->missiles;
    dst->maxmissiles = s->maxmissiles;
    dst->torpedos = s->torpedos;
    dst->maxtorpedos = s->maxtorpedos;
    dst->rockets = s->rockets;
    dst->maxrockets = s->maxrockets;
    dst->chaff = s->chaff;
    dst->maxchaff = s->maxchaff;
    dst->maxenergy = s->maxenergy;
    dst->energy = s->energy;
    dst->shield = s->shield;
    dst->maxshield = s->maxshield;
    dst->hull = s->hull;
    dst->maxhull = s->maxhull;
    dst->cockpit = s->cockpit;
    dst->shipyard = s->shipyard;
    dst->entrance = s->entrance;
    dst->hanger = s->hanger;
    dst->engineroom = s->engineroom;
    dst->navseat = s->navseat;
    dst->pilotseat = s->pilotseat;
    dst->coseat = s->coseat;
    dst->gunseat = s->gunseat;
    dst->alarm = s->alarm;
    dst->maxcargo = s->maxcargo;
    dst->maxintmodules = s->maxintmodules;
    dst->maxextmodules = s->maxextmodules;
    dst->shipID = s->shipID;

    if (s->mod)
    {
        CREATE(dst->mod, SHIP_MOD_DATA, 1);
        *dst->mod = *s->mod;
    }

    auto it = s_ship_room_ranges.find(s);
    if (it != s_ship_room_ranges.end())
        s_ship_room_ranges[dst] = it->second;
    else
        s_ship_room_ranges[dst] = std::make_pair(s->get_firstroom(), s->get_lastroom());

    return dst;
}

void ship_olc_free_clone(void* obj)
{
    SHIP_DATA* ship = static_cast<SHIP_DATA*>(obj);
    if (!ship)
        return;

    s_ship_room_ranges.erase(ship);

    if (ship->filename)
        STR_DISPOSE(ship->filename);
    if (ship->dest)
        STRFREE(ship->dest);
    if (ship->owner)
        STRFREE(ship->owner);
    if (ship->copilot)
        STRFREE(ship->copilot);
    if (ship->pilot)
        STRFREE(ship->pilot);
    if (ship->home)
        STRFREE(ship->home);
    if (ship->name)
        STRFREE(ship->name);
    if (ship->personalname)
        STRFREE(ship->personalname);
    if (ship->description)
        STRFREE(ship->description);
    if (ship->templatestring)
        STRFREE(ship->templatestring);

    if (ship->mod)
        DISPOSE(ship->mod);

    DISPOSE(ship);
}

void ship_olc_apply_changes(void* original, void* working)
{
    SHIP_DATA* dst = static_cast<SHIP_DATA*>(original);
    SHIP_DATA* src = static_cast<SHIP_DATA*>(working);
    if (!dst || !src)
        return;

    const bool filename_changed = (!dst->filename && src->filename)
        || (dst->filename && !src->filename)
        || (dst->filename && src->filename && strcmp(dst->filename, src->filename) != 0);

    const bool owner_changed = (!dst->owner && src->owner)
        || (dst->owner && !src->owner)
        || (dst->owner && src->owner && str_cmp(dst->owner, src->owner) != 0)
        || (dst->type != src->type)
        || (dst->shipclass != src->shipclass);

    if (owner_changed && dst->type != MOB_SHIP && dst->owner && dst->owner[0] != '\0')
    {
        if (CLAN_DATA* old_clan = get_clan(dst->owner))
        {
            if (dst->shipclass <= SHIP_PLATFORM)
                old_clan->spacecraft--;
            else
                old_clan->vehicles--;
        }
    }

    if (dst->filename)
        STR_DISPOSE(dst->filename);
    dst->filename = src->filename ? str_dup(src->filename) : nullptr;

    if (dst->name)
        STRFREE(dst->name);
    dst->name = src->name ? STRALLOC(src->name) : STRALLOC("");

    if (dst->personalname)
        STRFREE(dst->personalname);
    dst->personalname = src->personalname ? STRALLOC(src->personalname) : STRALLOC("");

    if (dst->home)
        STRFREE(dst->home);
    dst->home = src->home ? STRALLOC(src->home) : STRALLOC("");

    if (dst->description)
        STRFREE(dst->description);
    dst->description = src->description ? STRALLOC(src->description) : STRALLOC("");

    if (dst->owner)
        STRFREE(dst->owner);
    dst->owner = src->owner ? STRALLOC(src->owner) : STRALLOC("");

    if (dst->pilot)
        STRFREE(dst->pilot);
    dst->pilot = src->pilot ? STRALLOC(src->pilot) : STRALLOC("");

    if (dst->copilot)
        STRFREE(dst->copilot);
    dst->copilot = src->copilot ? STRALLOC(src->copilot) : STRALLOC("");

    if (dst->dest)
        STRFREE(dst->dest);
    dst->dest = src->dest ? STRALLOC(src->dest) : STRALLOC("");

    dst->type = src->type;
    dst->shipclass = src->shipclass;
    dst->comm = src->comm;
    dst->sensor = src->sensor;
    dst->astro_array = src->astro_array;
    dst->hyperspeed = src->hyperspeed;
    dst->realspeed = src->realspeed;
    dst->lasers = src->lasers;
    dst->ions = src->ions;
    dst->tractorbeam = src->tractorbeam;
    dst->manuever = src->manuever;
    dst->dockingports = src->dockingports;
    dst->guard = src->guard;
    dst->missiles = src->missiles;
    dst->maxmissiles = src->maxmissiles;
    dst->torpedos = src->torpedos;
    dst->maxtorpedos = src->maxtorpedos;
    dst->rockets = src->rockets;
    dst->maxrockets = src->maxrockets;
    dst->chaff = src->chaff;
    dst->maxchaff = src->maxchaff;
    dst->maxenergy = src->maxenergy;
    dst->energy = src->energy;
    dst->shield = src->shield;
    dst->maxshield = src->maxshield;
    dst->hull = src->hull;
    dst->maxhull = src->maxhull;
    dst->cockpit = src->cockpit;
    dst->shipyard = src->shipyard;
    dst->entrance = src->entrance;
    dst->hanger = src->hanger;
    dst->engineroom = src->engineroom;
    dst->navseat = src->navseat;
    dst->pilotseat = src->pilotseat;
    dst->coseat = src->coseat;
    dst->gunseat = src->gunseat;
    dst->alarm = src->alarm;
    dst->maxcargo = src->maxcargo;
    dst->maxintmodules = src->maxintmodules;
    dst->maxextmodules = src->maxextmodules;

    if (dst->mod && src->mod)
    {
        dst->mod->gravitypower = src->mod->gravitypower;
        dst->mod->gravproj = src->mod->gravproj;
    }

    auto it = s_ship_room_ranges.find(src);
    if (it != s_ship_room_ranges.end())
    {
        if (it->second.first != dst->get_firstroom() || it->second.second != dst->get_lastroom())
            dst->set_room_range(it->second.first, it->second.second);
    }

    if (owner_changed && dst->type != MOB_SHIP && dst->owner && dst->owner[0] != '\0')
    {
        if (CLAN_DATA* new_clan = get_clan(dst->owner))
        {
            if (dst->shipclass <= SHIP_PLATFORM)
                new_clan->spacecraft++;
            else
                new_clan->vehicles++;
        }
    }

    dst->dirty = true;

    if (filename_changed && dst->game)
    {
        save_ship(dst);
        write_ship_list(dst->game);
    }
}

void ship_olc_save(CHAR_DATA* ch, void* original)
{
    SHIP_DATA* ship = static_cast<SHIP_DATA*>(original);
    if (!ch || !ship)
        return;

    ship->dirty = true;
    save_ship(ship);
    ch_printf(ch, "Ship '%s' saved.\n", ship->name ? ship->name : "(unnamed)");
}

bool ship_olc_inline_interpret(CHAR_DATA* ch, const std::string& command, const std::string& argument)
{
    return olc_generic_inline_interpret(ch, OlcEditMode::SHIP_INLINE, get_ship_schema(), command, argument, olc_ship_edit_help);
}

const OlcOps ship_olc_ops =
{
    ship_olc_clone,
    ship_olc_free_clone,
    ship_olc_apply_changes,
    ship_olc_save,
    nullptr,
    nullptr,
    ship_olc_inline_interpret,
    OlcInterpretStage::EARLY,
    olc_world_show<SHIP_DATA, get_ship_schema>,
    olc_world_show_help<SHIP_DATA, get_ship_schema>,
    olc_world_set_field<SHIP_DATA, get_ship_schema>,
    olc_ship_edit_revert,
    olc_world_is_field_name<SHIP_DATA, get_ship_schema>,
    olc_world_finish_editor<SHIP_DATA, get_ship_schema>,
    olc_world_custom_show_full<SHIP_DATA, olc_show_ship>
};

} // namespace

/* -------------------------------------------------------------------------
 * Public Schemas
 * ------------------------------------------------------------------------- */

const OlcSchema<AREA_DATA>* get_area_schema()
{
    static auto make_area_filename_field = []()
    {
        OlcField<AREA_DATA> f = make_olc_custom_value_field<AREA_DATA>(
            "filename", OlcValueType::STRING, nullptr, OlcMetaType::NONE,
            [](AREA_DATA*, const std::string&) -> bool { return false; },
            [](AREA_DATA* a) -> std::string { return get_str_field(a->filename); },
            "Area filename (read-only; use 'aset <area> filename <new>' to rename)");
        f.editable_check = [](const AREA_DATA*) -> const char*
        {
            return "Use 'aset <area> filename <new>' to rename area files.\n";
        };
        return f;
    };

    static std::vector<OlcField<AREA_DATA>> area_fields =
    {
        make_area_filename_field(),
        make_olc_custom_value_field<AREA_DATA>(
            "name", OlcValueType::STRING, nullptr, OlcMetaType::NONE,
            [](AREA_DATA* a, const std::string& value) -> bool
            {
                if (value.empty())
                    return false;
                return set_str_field_nohash(a->name, value);
            },
            [](AREA_DATA* a) -> std::string
            {
                return get_str_field(a->name);
            },
            "Display name of the area"),
        make_olc_string_field<AREA_DATA>("author", &AREA_DATA::author, "Area author name"),
        make_olc_custom_value_field<AREA_DATA>(
            "resetmsg", OlcValueType::STRING, nullptr, OlcMetaType::NONE,
            [](AREA_DATA* a, const std::string& value) -> bool
            {
                if (!str_cmp(value, "clear") || !str_cmp(value, "none"))
                {
                    if (a->resetmsg)
                        STR_DISPOSE(a->resetmsg);
                    return true;
                }
                return set_str_field_nohash(a->resetmsg, value);
            },
            [](AREA_DATA* a) -> std::string
            {
                return get_str_field(a->resetmsg);
            },
            "Area reset message ('clear' to remove)"),
        make_olc_int_field<AREA_DATA>("resetfreq", &AREA_DATA::reset_frequency, "Area reset frequency in minutes", 0, 10000),
        make_olc_flag_field<AREA_DATA>("flags", &AREA_DATA::flags, area_flag_names, "Area flags (nopkill, noquest, changed)"),
        make_olc_int_field<AREA_DATA>("low_room", &AREA_DATA::low_r_vnum, "Lowest room vnum in area", 0, 2000000000),
        make_olc_int_field<AREA_DATA>("hi_room", &AREA_DATA::hi_r_vnum, "Highest room vnum in area", 0, 2000000000),
        make_olc_int_field<AREA_DATA>("low_obj", &AREA_DATA::low_o_vnum, "Lowest object vnum in area", 0, 2000000000),
        make_olc_int_field<AREA_DATA>("hi_obj", &AREA_DATA::hi_o_vnum, "Highest object vnum in area", 0, 2000000000),
        make_olc_int_field<AREA_DATA>("low_mob", &AREA_DATA::low_m_vnum, "Lowest mobile vnum in area", 0, 2000000000),
        make_olc_int_field<AREA_DATA>("hi_mob", &AREA_DATA::hi_m_vnum, "Highest mobile vnum in area", 0, 2000000000),
        make_olc_int_field<AREA_DATA>("low_soft", &AREA_DATA::low_soft_range, "Soft minimum level range", 0, MAX_LEVEL),
        make_olc_int_field<AREA_DATA>("hi_soft", &AREA_DATA::hi_soft_range, "Soft maximum level range", 0, MAX_LEVEL),
        make_olc_int_field<AREA_DATA>("low_hard", &AREA_DATA::low_hard_range, "Hard minimum level range", 0, MAX_LEVEL),
        make_olc_int_field<AREA_DATA>("hi_hard", &AREA_DATA::hi_hard_range, "Hard maximum level range", 0, MAX_LEVEL),
        make_olc_int_field<AREA_DATA>("low_economy", &AREA_DATA::low_economy, "Area economy low credits", 0, INT_MAX),
        make_olc_int_field<AREA_DATA>("high_economy", &AREA_DATA::high_economy, "Area economy billions", 0, INT_MAX),
        make_olc_custom_value_field<AREA_DATA>(
            "planet", OlcValueType::STRING, nullptr, OlcMetaType::NONE,
            [](AREA_DATA* a, const std::string& value) -> bool
            {
                if (!str_cmp(value, "none") || !str_cmp(value, "clear"))
                {
                    a->planet = nullptr;
                    return true;
                }
                PLANET_DATA* p = get_planet(value);
                if (!p)
                    return false;
                a->planet = p;
                return true;
            },
            [](AREA_DATA* a) -> std::string
            {
                return (a->planet && a->planet->name) ? a->planet->name : "none";
            },
            "Assigned planet name ('none' to unassign)")
    };

    static OlcSchema<AREA_DATA> area_schema;
    area_schema.name = "area";
    area_schema.fields = &area_fields;
    return &area_schema;
}

const OlcSchema<RESET_DATA>* get_reset_schema()
{
    static std::vector<OlcField<RESET_DATA>> reset_fields =
    {
        make_olc_custom_value_field<RESET_DATA>(
            "command", OlcValueType::STRING, nullptr, OlcMetaType::NONE,
            [](RESET_DATA* r, const std::string& value) -> bool
            {
                char cmd = 0;
                if (!olc_parse_reset_command(value, cmd))
                    return false;
                r->command = cmd;
                return true;
            },
            [](RESET_DATA* r) -> std::string
            {
                return std::string(1, r->command ? r->command : '?');
            },
            "Reset command letter: M(ob), O(bj), P(ut), G(ive), E(quip), D(oor), R(and), T(rap), H(ide), B(it)"),
        make_olc_int_field<RESET_DATA>("extra", &RESET_DATA::extra, "Extra parameter (nesting/flags)", INT_MIN, INT_MAX),
        make_olc_int_field<RESET_DATA>("arg1", &RESET_DATA::arg1, "First reset argument (vnum/room)", INT_MIN, INT_MAX),
        make_olc_int_field<RESET_DATA>("arg2", &RESET_DATA::arg2, "Second reset argument (limit/wearloc/door)", INT_MIN, INT_MAX),
        make_olc_int_field<RESET_DATA>("arg3", &RESET_DATA::arg3, "Third reset argument (room/limit/state)", INT_MIN, INT_MAX)
    };

    static OlcSchema<RESET_DATA> reset_schema;
    reset_schema.name = "reset";
    reset_schema.fields = &reset_fields;
    return &reset_schema;
}

const OlcSchema<MPROG_DATA>* get_mudprog_schema()
{
    static std::vector<OlcField<MPROG_DATA>> mudprog_fields =
    {
        make_olc_custom_value_field<MPROG_DATA>(
            "type", OlcValueType::ENUM, mudprog_type_names, OlcMetaType::ENUM_FLAG,
            [](MPROG_DATA* mp, const std::string& value) -> bool
            {
                int mask = 0;
                if (!olc_parse_mprog_type(value, mask))
                    return false;
                mp->type = mask;
                return true;
            },
            [](MPROG_DATA* mp) -> std::string
            {
                return olc_format_mprog_type(mp->type);
            },
            "MUDProg trigger type"),
        make_olc_int_field<MPROG_DATA>("resetdelay", &MPROG_DATA::resetdelay, "Reset delay counter", 0, 100000),
        make_olc_bool_field<MPROG_DATA>("triggered", &MPROG_DATA::triggered, "Whether script trigger is currently active"),
        make_olc_string_field<MPROG_DATA>("arglist", &MPROG_DATA::arglist, "Trigger argument string"),
        make_olc_editor_field<MPROG_DATA>("comlist", &MPROG_DATA::comlist, SUB_MPROG_EDIT, "Program script body (enters text editor)")
    };

    static OlcSchema<MPROG_DATA> mudprog_schema;
    mudprog_schema.name = "mudprog";
    mudprog_schema.fields = &mudprog_fields;
    return &mudprog_schema;
}

const OlcSchema<PLANET_DATA>* get_planet_schema()
{
    static auto make_planet_filename_field = []()
    {
        OlcField<PLANET_DATA> f = make_olc_custom_value_field<PLANET_DATA>(
            "filename", OlcValueType::STRING, nullptr, OlcMetaType::NONE,
            [](PLANET_DATA*, const std::string&) -> bool { return false; },
            [](PLANET_DATA* p) -> std::string { return get_str_field(p->filename); },
            "Planet filename (read-only; use 'setplanet <planet> filename <new>' to rename)");
        f.editable_check = [](const PLANET_DATA*) -> const char*
        {
            return "Use 'setplanet <planet> filename <new>' to rename planet files.\n";
        };
        return f;
    };

    static std::vector<OlcField<PLANET_DATA>> planet_fields =
    {
        make_planet_filename_field(),
        make_olc_custom_value_field<PLANET_DATA>(
            "name", OlcValueType::STRING, nullptr, OlcMetaType::NONE,
            [](PLANET_DATA* p, const std::string& value) -> bool
            {
                if (value.empty())
                    return false;
                auto orig_it = s_planet_clone_originals.find(p);
                PLANET_DATA* self_orig = (orig_it != s_planet_clone_originals.end()) ? orig_it->second : p;
                PLANET_DATA* existing = get_planet(value);
                if (existing && existing != self_orig)
                    return false;
                return set_str_field(p->name, value);
            },
            [](PLANET_DATA* p) -> std::string
            {
                return get_str_field(p->name);
            },
            "Unique planet name"),
        make_olc_int_field<PLANET_DATA>("base_value", &PLANET_DATA::base_value, "Planet base economic value", 0, INT_MAX),
        make_olc_int_field<PLANET_DATA>("population", &PLANET_DATA::population, "Planet population count", 0, INT_MAX),
        make_olc_custom_value_field<PLANET_DATA>(
            "pop_support", OlcValueType::STRING, nullptr, OlcMetaType::NONE,
            [](PLANET_DATA* p, const std::string& value) -> bool
            {
                if (value.empty())
                    return false;
                try
                {
                    size_t pos = 0;
                    float f = std::stof(value, &pos);
                    if (pos != value.size())
                        return false;
                    if (f < -100.0f || f > 100.0f)
                        return false;
                    p->pop_support = f;
                    return true;
                }
                catch (...)
                {
                    return false;
                }
            },
            [](PLANET_DATA* p) -> std::string
            {
                char buf[64];
                snprintf(buf, sizeof(buf), "%.2f", static_cast<double>(p->pop_support));
                return buf;
            },
            "Population support (-100.0 to 100.0)"),
        make_olc_custom_value_field<PLANET_DATA>(
            "flags", OlcValueType::FLAG, planet_attr_flag_names, OlcMetaType::FLAG_TABLE,
            [](PLANET_DATA* p, const std::string& value) -> bool
            {
                BitSet bs;
                if (p->flags)
                    bs.set(0);
                if (!bitset_apply_from_string(bs, value, planet_attr_flag_names))
                    return false;
                p->flags = bs.test(0);
                return true;
            },
            [](PLANET_DATA* p) -> std::string
            {
                return p->flags ? "nocapture" : "none";
            },
            "Planet flags (nocapture)"),
        make_olc_custom_value_field<PLANET_DATA>(
            "governed_by", OlcValueType::STRING, nullptr, OlcMetaType::NONE,
            [](PLANET_DATA* p, const std::string& value) -> bool
            {
                if (!str_cmp(value, "none") || !str_cmp(value, "clear"))
                {
                    p->governed_by = nullptr;
                    return true;
                }
                CLAN_DATA* clan = get_clan(value);
                if (!clan)
                    return false;
                p->governed_by = clan;
                return true;
            },
            [](PLANET_DATA* p) -> std::string
            {
                return (p->governed_by && p->governed_by->name) ? p->governed_by->name : "none";
            },
            "Governing clan name ('none' to clear)"),
        make_olc_custom_value_field<PLANET_DATA>(
            "spaceobject", OlcValueType::STRING, nullptr, OlcMetaType::NONE,
            [](PLANET_DATA* p, const std::string& value) -> bool
            {
                if (!str_cmp(value, "none") || !str_cmp(value, "clear"))
                {
                    p->spaceobject = nullptr;
                    return true;
                }
                SPACE_DATA* so = spaceobject_from_name(p->game, value);
                if (!so)
                    return false;
                auto orig_it = s_planet_clone_originals.find(p);
                PLANET_DATA* self_orig = (orig_it != s_planet_clone_originals.end()) ? orig_it->second : p;
                if (so->planet && so->planet != self_orig)
                    return false;
                p->spaceobject = so;
                return true;
            },
            [](PLANET_DATA* p) -> std::string
            {
                return (p->spaceobject && p->spaceobject->name) ? p->spaceobject->name : "none";
            },
            "Linked spaceobject name ('none' to unlink)")
    };

    static OlcSchema<PLANET_DATA> planet_schema;
    planet_schema.name = "planet";
    planet_schema.fields = &planet_fields;
    return &planet_schema;
}

const OlcSchema<SHIP_DATA>* get_ship_schema()
{
    static std::vector<OlcField<SHIP_DATA>> ship_fields =
    {
        make_olc_string_field<SHIP_DATA>("name", &SHIP_DATA::name, "Ship designation name"),
        make_olc_string_field<SHIP_DATA>("personalname", &SHIP_DATA::personalname, "Ship personal name"),
        make_olc_custom_value_field<SHIP_DATA>(
            "filename", OlcValueType::STRING, nullptr, OlcMetaType::NONE,
            [](SHIP_DATA* s, const std::string& value) -> bool
            {
                if (!olc_world_valid_filename(value) || !str_cmp(value, SHIP_LIST))
                    return false;
                return set_str_field_nohash(s->filename, value);
            },
            [](SHIP_DATA* s) -> std::string
            {
                return get_str_field(s->filename);
            },
            "Ship save filename"),
        make_olc_string_field<SHIP_DATA>("home", &SHIP_DATA::home, "Ship home port / spaceobject"),
        make_olc_string_field<SHIP_DATA>("owner", &SHIP_DATA::owner, "Ship owner name or clan"),
        make_olc_string_field<SHIP_DATA>("pilot", &SHIP_DATA::pilot, "Authorized pilot"),
        make_olc_string_field<SHIP_DATA>("copilot", &SHIP_DATA::copilot, "Authorized copilot"),
        make_olc_string_field<SHIP_DATA>("dest", &SHIP_DATA::dest, "Current destination"),
        make_olc_editor_field<SHIP_DATA>("description", &SHIP_DATA::description, SUB_SHIP_DESC, "Ship description (enters text editor)"),
        make_olc_enum_flag_field<SHIP_DATA>("type", &SHIP_DATA::type, ship_type_names, "Ship faction/type"),
        make_olc_enum_flag_field<SHIP_DATA>("shipclass", &SHIP_DATA::shipclass, ship_class_names, "Ship class"),
        make_olc_int_field<SHIP_DATA>("manuever", &SHIP_DATA::manuever, "Ship maneuverability rating", 0, 250),
        make_olc_int_field<SHIP_DATA>("realspeed", &SHIP_DATA::realspeed, "Ship sublight speed", 0, 255),
        make_olc_int_field<SHIP_DATA>("hyperspeed", &SHIP_DATA::hyperspeed, "Ship hyperdrive speed", 0, 255),
        make_olc_int_field<SHIP_DATA>("tractorbeam", &SHIP_DATA::tractorbeam, "Tractorbeam strength", 0, 255),
        make_olc_int_field<SHIP_DATA>("comm", &SHIP_DATA::comm, "Communications rating", 0, 255),
        make_olc_int_field<SHIP_DATA>("sensor", &SHIP_DATA::sensor, "Sensor rating", 0, 255),
        make_olc_int_field<SHIP_DATA>("astro_array", &SHIP_DATA::astro_array, "Astro-navigation array rating", 0, 255),
        make_olc_int_field<SHIP_DATA>("lasers", &SHIP_DATA::lasers, "Laser count", 0, 20),
        make_olc_int_field<SHIP_DATA>("ions", &SHIP_DATA::ions, "Ion cannon count", 0, 20),
        make_olc_int_field<SHIP_DATA>("missiles", &SHIP_DATA::missiles, "Current missiles", 0, 255),
        make_olc_int_field<SHIP_DATA>("maxmissiles", &SHIP_DATA::maxmissiles, "Max missiles", 0, 255),
        make_olc_int_field<SHIP_DATA>("torpedos", &SHIP_DATA::torpedos, "Current torpedos", 0, 255),
        make_olc_int_field<SHIP_DATA>("maxtorpedos", &SHIP_DATA::maxtorpedos, "Max torpedos", 0, 255),
        make_olc_int_field<SHIP_DATA>("rockets", &SHIP_DATA::rockets, "Current rockets", 0, 255),
        make_olc_int_field<SHIP_DATA>("maxrockets", &SHIP_DATA::maxrockets, "Max rockets", 0, 255),
        make_olc_int_field<SHIP_DATA>("chaff", &SHIP_DATA::chaff, "Current chaff", 0, 255),
        make_olc_int_field<SHIP_DATA>("maxchaff", &SHIP_DATA::maxchaff, "Max chaff", 0, 255),
        make_olc_int_field<SHIP_DATA>("shield", &SHIP_DATA::shield, "Current shield", 0, 30000),
        make_olc_int_field<SHIP_DATA>("maxshield", &SHIP_DATA::maxshield, "Max shield", 0, 30000),
        make_olc_int_field<SHIP_DATA>("hull", &SHIP_DATA::hull, "Current hull", 1, 30000),
        make_olc_int_field<SHIP_DATA>("maxhull", &SHIP_DATA::maxhull, "Max hull", 1, 30000),
        make_olc_int_field<SHIP_DATA>("energy", &SHIP_DATA::energy, "Current energy", 0, 30000),
        make_olc_int_field<SHIP_DATA>("maxenergy", &SHIP_DATA::maxenergy, "Max energy", 0, 30000),
        make_olc_int_field<SHIP_DATA>("maxcargo", &SHIP_DATA::maxcargo, "Max cargo capacity", 0, 30000),
        make_olc_int_field<SHIP_DATA>("dockingports", &SHIP_DATA::dockingports, "Docking port count (-1..20)", -1, 20),
        make_olc_int_field<SHIP_DATA>("alarm", &SHIP_DATA::alarm, "Alarm level (0..5)", 0, 5),
        make_olc_bool_field<SHIP_DATA>("guard", &SHIP_DATA::guard, "Whether ship guard mode is enabled"),
        make_olc_int_field<SHIP_DATA>("maxintmodules", &SHIP_DATA::maxintmodules, "Maximum internal modules", 0, 1000),
        make_olc_int_field<SHIP_DATA>("maxextmodules", &SHIP_DATA::maxextmodules, "Maximum external modules", 0, 1000),
        make_olc_custom_value_field<SHIP_DATA>(
            "gravitypower", OlcValueType::INT, nullptr, OlcMetaType::NONE,
            [](SHIP_DATA* s, const std::string& value) -> bool
            {
                if (!s->mod)
                    return false;
                return set_int_field(s->mod->gravitypower, value, 0, 100000);
            },
            [](SHIP_DATA* s) -> std::string
            {
                return std::to_string(s->mod ? s->mod->gravitypower : 0);
            },
            "Gravity well power rating", 0, 100000),
        make_olc_custom_value_field<SHIP_DATA>(
            "gravproj", OlcValueType::INT, nullptr, OlcMetaType::NONE,
            [](SHIP_DATA* s, const std::string& value) -> bool
            {
                if (!s->mod)
                    return false;
                return set_int_field(s->mod->gravproj, value, 0, std::max(0, s->mod->gravitypower));
            },
            [](SHIP_DATA* s) -> std::string
            {
                return std::to_string(s->mod ? s->mod->gravproj : 0);
            },
            "Active gravity projector power", 0, 100000),
        make_olc_custom_value_field<SHIP_DATA>(
            "firstroom", OlcValueType::INT, nullptr, OlcMetaType::NONE,
            [](SHIP_DATA* s, const std::string& value) -> bool
            {
                int v = 0;
                if (!olc_format_parse_strict_int(value, v) || v <= 0 || !get_room_index(v))
                    return false;
                int last = olc_ship_get_room_last(s);
                if (last < v)
                    last = v;
                s_ship_room_ranges[s] = std::make_pair(v, last);
                return true;
            },
            [](SHIP_DATA* s) -> std::string
            {
                return std::to_string(olc_ship_get_room_first(s));
            },
            "First interior room vnum", 1, 2000000000),
        make_olc_custom_value_field<SHIP_DATA>(
            "lastroom", OlcValueType::INT, nullptr, OlcMetaType::NONE,
            [](SHIP_DATA* s, const std::string& value) -> bool
            {
                int v = 0;
                int first = olc_ship_get_room_first(s);
                if (!olc_format_parse_strict_int(value, v) || first <= 0 || v < first || !get_room_index(v))
                    return false;
                s_ship_room_ranges[s] = std::make_pair(first, v);
                return true;
            },
            [](SHIP_DATA* s) -> std::string
            {
                return std::to_string(olc_ship_get_room_last(s));
            },
            "Last interior room vnum", 1, 2000000000),
        make_olc_custom_value_field<SHIP_DATA>(
            "cockpit", OlcValueType::INT, nullptr, OlcMetaType::NONE,
            [](SHIP_DATA* s, const std::string& value) -> bool
            {
                int v = 0;
                if (!olc_format_parse_strict_int(value, v) || !olc_ship_room_in_range(s, v))
                    return false;
                s->cockpit = v;
                return true;
            },
            [](SHIP_DATA* s) -> std::string { return std::to_string(s->cockpit); },
            "Cockpit room vnum", 1, 2000000000),
        make_olc_custom_value_field<SHIP_DATA>(
            "entrance", OlcValueType::INT, nullptr, OlcMetaType::NONE,
            [](SHIP_DATA* s, const std::string& value) -> bool
            {
                int v = 0;
                if (!olc_format_parse_strict_int(value, v) || !olc_ship_room_in_range(s, v))
                    return false;
                s->entrance = v;
                return true;
            },
            [](SHIP_DATA* s) -> std::string { return std::to_string(s->entrance); },
            "Entrance room vnum", 1, 2000000000),
        make_olc_custom_value_field<SHIP_DATA>(
            "hanger", OlcValueType::INT, nullptr, OlcMetaType::NONE,
            [](SHIP_DATA* s, const std::string& value) -> bool
            {
                int v = 0;
                if (!olc_format_parse_strict_int(value, v))
                    return false;
                if (v != 0 && !olc_ship_room_in_range(s, v))
                    return false;
                s->hanger = v;
                return true;
            },
            [](SHIP_DATA* s) -> std::string { return std::to_string(s->hanger); },
            "Hangar room vnum (0 for none)", 0, 2000000000),
        make_olc_custom_value_field<SHIP_DATA>(
            "engineroom", OlcValueType::INT, nullptr, OlcMetaType::NONE,
            [](SHIP_DATA* s, const std::string& value) -> bool
            {
                int v = 0;
                if (!olc_format_parse_strict_int(value, v) || !olc_ship_room_in_range(s, v))
                    return false;
                s->engineroom = v;
                return true;
            },
            [](SHIP_DATA* s) -> std::string { return std::to_string(s->engineroom); },
            "Engine room vnum", 1, 2000000000),
        make_olc_custom_value_field<SHIP_DATA>(
            "pilotseat", OlcValueType::INT, nullptr, OlcMetaType::NONE,
            [](SHIP_DATA* s, const std::string& value) -> bool
            {
                int v = 0;
                if (!olc_format_parse_strict_int(value, v) || !olc_ship_room_in_range(s, v))
                    return false;
                s->pilotseat = v;
                return true;
            },
            [](SHIP_DATA* s) -> std::string { return std::to_string(s->pilotseat); },
            "Pilot seat room vnum", 1, 2000000000),
        make_olc_custom_value_field<SHIP_DATA>(
            "coseat", OlcValueType::INT, nullptr, OlcMetaType::NONE,
            [](SHIP_DATA* s, const std::string& value) -> bool
            {
                int v = 0;
                if (!olc_format_parse_strict_int(value, v) || !olc_ship_room_in_range(s, v))
                    return false;
                s->coseat = v;
                return true;
            },
            [](SHIP_DATA* s) -> std::string { return std::to_string(s->coseat); },
            "Co-pilot seat room vnum", 1, 2000000000),
        make_olc_custom_value_field<SHIP_DATA>(
            "gunseat", OlcValueType::INT, nullptr, OlcMetaType::NONE,
            [](SHIP_DATA* s, const std::string& value) -> bool
            {
                int v = 0;
                if (!olc_format_parse_strict_int(value, v) || !olc_ship_room_in_range(s, v))
                    return false;
                s->gunseat = v;
                return true;
            },
            [](SHIP_DATA* s) -> std::string { return std::to_string(s->gunseat); },
            "Gunnery seat room vnum", 1, 2000000000),
        make_olc_custom_value_field<SHIP_DATA>(
            "navseat", OlcValueType::INT, nullptr, OlcMetaType::NONE,
            [](SHIP_DATA* s, const std::string& value) -> bool
            {
                int v = 0;
                if (!olc_format_parse_strict_int(value, v) || !olc_ship_room_in_range(s, v))
                    return false;
                s->navseat = v;
                return true;
            },
            [](SHIP_DATA* s) -> std::string { return std::to_string(s->navseat); },
            "Navigation seat room vnum", 1, 2000000000),
        make_olc_custom_value_field<SHIP_DATA>(
            "shipyard", OlcValueType::INT, nullptr, OlcMetaType::NONE,
            [](SHIP_DATA* s, const std::string& value) -> bool
            {
                int v = 0;
                if (!olc_format_parse_strict_int(value, v) || v < 0)
                    return false;
                if (v != 0 && !get_room_index(v))
                    return false;
                s->shipyard = v;
                return true;
            },
            [](SHIP_DATA* s) -> std::string { return std::to_string(s->shipyard); },
            "Shipyard room vnum (0 for none)", 0, 2000000000)
    };

    static OlcSchema<SHIP_DATA> ship_schema;
    ship_schema.name = "ship";
    ship_schema.fields = &ship_fields;
    return &ship_schema;
}

/* -------------------------------------------------------------------------
 * Show / Revert implementations
 * ------------------------------------------------------------------------- */

void olc_show_area(CHAR_DATA* ch, AREA_DATA* area, bool /*show_help*/, int /*term_width*/)
{
    if (!ch || !area)
        return;

    ch_printf(ch, "%s[Area %s]%s Name: %s%s%s\n",
        OLC_COL_HEADER,
        area->filename ? area->filename : "(none)",
        OLC_COL_RESET,
        OLC_COL_STRING,
        area->name ? area->name : "(none)",
        OLC_COL_RESET);
    ch_printf(ch, "Author: %s  Planet: %s  ResetFreq: %d  Flags: %s\n",
        area->author ? area->author : "(none)",
        (area->planet && area->planet->name) ? area->planet->name : "none",
        area->reset_frequency,
        get_flag_field(area->flags, area_flag_names).c_str());
    ch_printf(ch, "Rooms: %d..%d  Objs: %d..%d  Mobs: %d..%d\n",
        area->low_r_vnum, area->hi_r_vnum,
        area->low_o_vnum, area->hi_o_vnum,
        area->low_m_vnum, area->hi_m_vnum);
    ch_printf(ch, "Soft: %d..%d  Hard: %d..%d  Economy: %d high / %d low\n",
        area->low_soft_range, area->hi_soft_range,
        area->low_hard_range, area->hi_hard_range,
        area->high_economy, area->low_economy);
    ch_printf(ch, "Resetmsg: %s\n",
        (area->resetmsg && area->resetmsg[0]) ? area->resetmsg : "(default)");
}

void olc_show_reset(CHAR_DATA* ch, RESET_DATA* reset, bool /*show_help*/, int /*term_width*/)
{
    if (!ch || !reset)
        return;

    ch_printf(ch, "%s[Reset]%s command=%c  extra=%d  arg1=%d  arg2=%d  arg3=%d\n",
        OLC_COL_HEADER,
        OLC_COL_RESET,
        reset->command ? reset->command : '?',
        reset->extra,
        reset->arg1,
        reset->arg2,
        reset->arg3);
}

void olc_show_mudprog(CHAR_DATA* ch, MPROG_DATA* mprog, bool /*show_help*/, int /*term_width*/)
{
    if (!ch || !mprog)
        return;

    ch_printf(ch, "%s[MUDProg]%s Type: %s%s%s  ResetDelay: %d  Triggered: %s\n",
        OLC_COL_HEADER,
        OLC_COL_RESET,
        OLC_COL_ENUM,
        olc_format_mprog_type(mprog->type).c_str(),
        OLC_COL_RESET,
        mprog->resetdelay,
        mprog->triggered ? "true" : "false");
    ch_printf(ch, "Arglist: %s\n",
        (mprog->arglist && mprog->arglist[0]) ? mprog->arglist : "(none)");
    ch_printf(ch, "Comlist:\n%s\n",
        (mprog->comlist && mprog->comlist[0]) ? mprog->comlist : "(empty)");
}

void olc_show_planet(CHAR_DATA* ch, PLANET_DATA* planet, bool /*show_help*/, int /*term_width*/)
{
    if (!ch || !planet)
        return;

    ch_printf(ch, "%s[Planet]%s Name: %s%s%s  Filename: %s\n",
        OLC_COL_HEADER,
        OLC_COL_RESET,
        OLC_COL_STRING,
        planet->name ? planet->name : "(none)",
        OLC_COL_RESET,
        planet->filename ? planet->filename : "(none)");
    ch_printf(ch, "BaseValue: %ld  Population: %d  PopSupport: %.2f  Flags: %s\n",
        planet->base_value,
        planet->population,
        static_cast<double>(planet->pop_support),
        planet->flags ? "nocapture" : "none");
    ch_printf(ch, "GovernedBy: %s  Spaceobject: %s\n",
        (planet->governed_by && planet->governed_by->name) ? planet->governed_by->name : "none",
        (planet->spaceobject && planet->spaceobject->name) ? planet->spaceobject->name : "none");
}

void olc_show_ship(CHAR_DATA* ch, SHIP_DATA* ship, bool /*show_help*/, int /*term_width*/)
{
    if (!ch || !ship)
        return;

    ch_printf(ch, "%s[Ship]%s Name: %s%s%s (%s)  Filename: %s\n",
        OLC_COL_HEADER,
        OLC_COL_RESET,
        OLC_COL_STRING,
        ship->name ? ship->name : "(none)",
        OLC_COL_RESET,
        ship->personalname ? ship->personalname : "",
        ship->filename ? ship->filename : "(none)");
    ch_printf(ch, "Type: %s  Class: %s  Owner: %s  Home: %s\n",
        get_enum_flag_field(ship->type, ship_type_names).c_str(),
        get_enum_flag_field(ship->shipclass, ship_class_names).c_str(),
        (ship->owner && ship->owner[0]) ? ship->owner : "(none)",
        (ship->home && ship->home[0]) ? ship->home : "(none)");
    ch_printf(ch, "Pilot: %s  Copilot: %s  Dest: %s\n",
        (ship->pilot && ship->pilot[0]) ? ship->pilot : "(none)",
        (ship->copilot && ship->copilot[0]) ? ship->copilot : "(none)",
        (ship->dest && ship->dest[0]) ? ship->dest : "(none)");
    ch_printf(ch, "Hull: %d/%d  Shield: %d/%d  Energy: %d/%d\n",
        ship->hull, ship->maxhull,
        ship->shield, ship->maxshield,
        ship->energy, ship->maxenergy);
    ch_printf(ch, "Speed: %d  Hyper: %d  Maneuver: %d  Tractor: %d  Comm: %d  Sensor: %d  Astro: %d\n",
        ship->realspeed, ship->hyperspeed, ship->manuever,
        ship->tractorbeam, ship->comm, ship->sensor, ship->astro_array);
    ch_printf(ch, "Lasers: %d  Ions: %d  Missiles: %d/%d  Torpedos: %d/%d  Rockets: %d/%d  Chaff: %d/%d\n",
        ship->lasers, ship->ions,
        ship->missiles, ship->maxmissiles,
        ship->torpedos, ship->maxtorpedos,
        ship->rockets, ship->maxrockets,
        ship->chaff, ship->maxchaff);
    ch_printf(ch, "Rooms: %d..%d  Cockpit: %d  Entrance: %d  Hangar: %d  Engine: %d  Shipyard: %d\n",
        olc_ship_get_room_first(ship), olc_ship_get_room_last(ship),
        ship->cockpit, ship->entrance, ship->hanger, ship->engineroom, ship->shipyard);
    ch_printf(ch, "Seats: pilot=%d co=%d gun=%d nav=%d  DockingPorts: %d  MaxCargo: %d  Guard: %s\n",
        ship->pilotseat, ship->coseat, ship->gunseat, ship->navseat,
        ship->dockingports, ship->maxcargo, ship->guard ? "true" : "false");
    ch_printf(ch, "Description: %s\n",
        (ship->description && ship->description[0]) ? ship->description : "(none)");
}

bool olc_area_edit_revert(CHAR_DATA* ch)
{
    return olc_generic_edit_revert<AREA_DATA>(ch, OlcEditMode::AREA_INLINE, "Area");
}

bool olc_reset_edit_revert(CHAR_DATA* ch)
{
    return olc_generic_edit_revert<RESET_DATA>(ch, OlcEditMode::RESET_INLINE, "Reset");
}

bool olc_mudprog_edit_revert(CHAR_DATA* ch)
{
    return olc_generic_edit_revert<MPROG_DATA>(ch, OlcEditMode::MUDPROG_INLINE, "MUDProg");
}

bool olc_planet_edit_revert(CHAR_DATA* ch)
{
    return olc_generic_edit_revert<PLANET_DATA>(ch, OlcEditMode::PLANET_INLINE, "Planet");
}

bool olc_ship_edit_revert(CHAR_DATA* ch)
{
    return olc_generic_edit_revert<SHIP_DATA>(ch, OlcEditMode::SHIP_INLINE, "Ship");
}

/* -------------------------------------------------------------------------
 * Entry Dispatcher & do_* Commands
 * ------------------------------------------------------------------------- */

bool olc_dispatch_world_entry(CHAR_DATA* ch, const std::string& type, const std::string& rest)
{
    char buf[MSL] = {};

    if (olc_matches_word(type, "area") || olc_matches_word(type, "a"))
    {
        if (!olc_can_use_command(ch, "aedit"))
        {
            send_to_char("You do not have permission to edit areas (aedit)\n", ch);
            return true;
        }
        if (rest.empty())
        {
            send_to_char("Usage: olc area <area filename|here>\n", ch);
            return true;
        }
        snprintf(buf, sizeof(buf), "%s", rest.c_str());
        do_aedit(ch, buf);
        return true;
    }

    if (olc_matches_word(type, "reset") || olc_matches_word(type, "rs"))
    {
        if (!olc_can_use_command(ch, "rsedit"))
        {
            send_to_char("You do not have permission to edit resets (rsedit)\n", ch);
            return true;
        }
        if (rest.empty())
        {
            send_to_char("Usage: olc reset <area filename|here> [reset#]\n", ch);
            return true;
        }
        snprintf(buf, sizeof(buf), "%s", rest.c_str());
        do_rsedit(ch, buf);
        return true;
    }

    if (olc_matches_word(type, "mudprog") || olc_matches_word(type, "prog") ||
        olc_matches_word(type, "mprog") || olc_matches_word(type, "mp"))
    {
        if (!olc_can_use_command(ch, "progedit"))
        {
            send_to_char("You do not have permission to edit mudprogs (progedit)\n", ch);
            return true;
        }
        if (rest.empty())
        {
            send_to_char("Usage: olc mudprog <mob|obj|room> <target> [prog#]\n", ch);
            return true;
        }
        snprintf(buf, sizeof(buf), "%s", rest.c_str());
        do_progedit(ch, buf);
        return true;
    }

    if (olc_matches_word(type, "planet") || olc_matches_word(type, "p"))
    {
        if (!olc_can_use_command(ch, "pedit"))
        {
            send_to_char("You do not have permission to edit planets (pedit)\n", ch);
            return true;
        }
        if (rest.empty())
        {
            send_to_char("Usage: olc planet <planet name|here>\n", ch);
            return true;
        }
        snprintf(buf, sizeof(buf), "%s", rest.c_str());
        do_pedit(ch, buf);
        return true;
    }

    if (olc_matches_word(type, "ship") || olc_matches_word(type, "shi"))
    {
        if (!olc_can_use_command(ch, "shedit"))
        {
            send_to_char("You do not have permission to edit ships (shedit)\n", ch);
            return true;
        }
        if (rest.empty())
        {
            send_to_char("Usage: olc ship <ship name>\n", ch);
            return true;
        }
        snprintf(buf, sizeof(buf), "%s", rest.c_str());
        do_shedit(ch, buf);
        return true;
    }

    return false;
}

void do_aedit(CHAR_DATA* ch, char* argument)
{
    if (!ch || !ch->desc || ch->desc->closing || ch->desc->write_failed)
        return;

    if (IS_NPC(ch))
    {
        send_to_char("Huh?\n", ch);
        return;
    }

    if (olc_block_if_crafting_menu(ch))
        return;

    std::string argstr = argument ? argument : "";
    if (ch->desc->olc && ch->desc->olc->mode == OlcEditMode::AREA_INLINE)
    {
        if (argstr.empty())
        {
            olc_area_edit_help(ch);
            return;
        }
        do_olc(ch, argument);
        return;
    }

    std::string arg1;
    one_argument(argstr, arg1);
    if (arg1.empty())
    {
        send_to_char("Usage: aedit <area filename|here>\n", ch);
        return;
    }

    AREA_DATA* area = olc_world_find_area(ch, arg1);
    if (!area)
    {
        send_to_char("Area not found.\n", ch);
        return;
    }

    if (!olc_world_can_edit_area(ch, area))
    {
        send_to_char("You do not have permission to edit that area.\n", ch);
        return;
    }

    olc_world_start_session(
        ch, area, get_area_schema(), &area_olc_ops,
        OlcEditMode::AREA_INLINE, "Area",
        "Another builder is already editing that area.\n");
}

void do_rsedit(CHAR_DATA* ch, char* argument)
{
    if (!ch || !ch->desc || ch->desc->closing || ch->desc->write_failed)
        return;

    if (IS_NPC(ch))
    {
        send_to_char("Huh?\n", ch);
        return;
    }

    if (olc_block_if_crafting_menu(ch))
        return;

    std::string argstr = argument ? argument : "";
    if (ch->desc->olc && ch->desc->olc->mode == OlcEditMode::RESET_INLINE)
    {
        if (argstr.empty())
        {
            olc_reset_edit_help(ch);
            return;
        }
        do_olc(ch, argument);
        return;
    }

    std::string arg1;
    std::string arg2;
    argstr = one_argument(argstr, arg1);
    argstr = one_argument(argstr, arg2);

    if (arg1.empty())
    {
        send_to_char("Usage: rsedit <area filename|here> [reset#]\n", ch);
        send_to_char("   or: rsedit <area filename|here> add <cmd> <extra> <arg1> <arg2> <arg3>\n", ch);
        return;
    }

    AREA_DATA* area = olc_world_find_area(ch, arg1);
    if (!area)
    {
        send_to_char("Area not found.\n", ch);
        return;
    }

    if (!olc_world_can_edit_area(ch, area))
    {
        send_to_char("You do not have permission to edit resets in that area.\n", ch);
        return;
    }

    RESET_DATA* target_reset = nullptr;

    if (!str_cmp(arg2, "add"))
    {
        std::string scmd, sext, sa1, sa2, sa3;
        argstr = one_argument(argstr, scmd);
        argstr = one_argument(argstr, sext);
        argstr = one_argument(argstr, sa1);
        argstr = one_argument(argstr, sa2);
        argstr = one_argument(argstr, sa3);

        char cmd_char = 0;
        int extra = 0, a1 = 0, a2 = 0, a3 = 0;
        if (!olc_parse_reset_command(scmd, cmd_char)
            || !olc_format_parse_strict_int(sext, extra)
            || !olc_format_parse_strict_int(sa1, a1)
            || !olc_format_parse_strict_int(sa2, a2)
            || !olc_format_parse_strict_int(sa3, a3))
        {
            send_to_char("Usage: rsedit <area filename|here> add <cmd> <extra> <arg1> <arg2> <arg3>\n", ch);
            return;
        }

        if (ch->desc->olc || ch->substate == SUB_RESTRICTED || ch->editor != nullptr)
        {
            send_to_char("You cannot start a reset editor session right now.\n", ch);
            return;
        }

        target_reset = make_reset(cmd_char, extra, a1, a2, a3);
        target_reset->game = area->game;
        LINK(target_reset, area->first_reset, area->last_reset, next, prev);
    }
    else
    {
        int num = 1;
        if (!arg2.empty())
        {
            if (!olc_format_parse_strict_int(arg2, num) || num < 1)
            {
                send_to_char("Reset number must be a positive integer.\n", ch);
                return;
            }
        }

        int count = 0;
        for (RESET_DATA* r = area->first_reset; r; r = r->next)
        {
            if (++count == num)
            {
                target_reset = r;
                break;
            }
        }

        if (!target_reset)
        {
            send_to_char("Reset not found in that area.\n", ch);
            return;
        }
    }

    olc_world_start_session(
        ch, target_reset, get_reset_schema(), &reset_olc_ops,
        OlcEditMode::RESET_INLINE, "Reset",
        "Another builder is already editing that reset.\n",
        OlcOwnerKind::AREA, area);
}

void do_progedit(CHAR_DATA* ch, char* argument)
{
    if (!ch || !ch->desc || ch->desc->closing || ch->desc->write_failed)
        return;

    if (IS_NPC(ch))
    {
        send_to_char("Huh?\n", ch);
        return;
    }

    if (olc_block_if_crafting_menu(ch))
        return;

    std::string argstr = argument ? argument : "";
    if (ch->desc->olc && ch->desc->olc->mode == OlcEditMode::MUDPROG_INLINE)
    {
        if (argstr.empty())
        {
            olc_mudprog_edit_help(ch);
            return;
        }
        do_olc(ch, argument);
        return;
    }

    std::string kind_arg, target_arg, action_arg;
    argstr = one_argument(argstr, kind_arg);
    argstr = one_argument(argstr, target_arg);
    argstr = one_argument(argstr, action_arg);

    if (kind_arg.empty() || target_arg.empty())
    {
        send_to_char("Usage: progedit <mob|obj|room> <target> [prog#]\n", ch);
        send_to_char("   or: progedit <mob|obj|room> <target> add <type> <arglist>\n", ch);
        return;
    }

    OlcOwnerKind owner_kind = OlcOwnerKind::NONE;
    void* owner_ptr = nullptr;
    MPROG_DATA** prog_head = nullptr;
    int* progtypes_ptr = nullptr;

    if (olc_matches_word(kind_arg, "mobile") || olc_matches_word(kind_arg, "mob"))
    {
        MOB_INDEX_DATA* mob_idx = is_number(target_arg) ? get_mob_index(strtoi(target_arg)) : nullptr;
        if (!mob_idx)
        {
            CHAR_DATA* victim = (get_trust(ch) < LEVEL_GOD)
                ? get_char_room(ch, target_arg)
                : get_char_world(ch, target_arg);
            if (victim && IS_NPC(victim))
                mob_idx = victim->pIndexData;
        }
        if (!mob_idx)
        {
            send_to_char("Mobile prototype not found.\n", ch);
            return;
        }
        if (!can_medit(ch, mob_idx))
            return;

        owner_kind = OlcOwnerKind::MOB_INDEX;
        owner_ptr = mob_idx;
        prog_head = &mob_idx->mudprogs;
        progtypes_ptr = &mob_idx->progtypes;
    }
    else if (olc_matches_word(kind_arg, "object") || olc_matches_word(kind_arg, "obj"))
    {
        OBJ_INDEX_DATA* obj_idx = is_number(target_arg) ? get_obj_index(strtoi(target_arg)) : nullptr;
        if (!obj_idx)
        {
            OBJ_DATA* obj = (get_trust(ch) < LEVEL_GOD)
                ? get_obj_carry(ch, target_arg)
                : get_obj_world(ch, target_arg);
            if (obj)
                obj_idx = obj->pIndexData;
        }
        if (!obj_idx)
        {
            send_to_char("Object prototype not found.\n", ch);
            return;
        }
        if (!can_oedit(ch, obj_idx))
            return;

        owner_kind = OlcOwnerKind::OBJ_INDEX;
        owner_ptr = obj_idx;
        prog_head = &obj_idx->mudprogs;
        progtypes_ptr = &obj_idx->progtypes;
    }
    else if (olc_matches_word(kind_arg, "room"))
    {
        ROOM_INDEX_DATA* room = nullptr;
        if (!str_cmp(target_arg, "here"))
            room = ch->in_room;
        else if (is_number(target_arg))
            room = get_room_index(strtoi(target_arg));
        else
            room = find_location(ch, target_arg);

        if (!room)
        {
            send_to_char("Room not found.\n", ch);
            return;
        }
        if (!can_rmodify(ch, room))
            return;

        owner_kind = OlcOwnerKind::ROOM_INDEX;
        owner_ptr = room;
        prog_head = &room->mudprogs;
        progtypes_ptr = &room->progtypes;
    }
    else
    {
        send_to_char("Usage: progedit <mob|obj|room> <target> [prog#]\n", ch);
        send_to_char("   or: progedit <mob|obj|room> <target> add <type> <arglist>\n", ch);
        return;
    }

    MPROG_DATA* target_prog = nullptr;

    if (!str_cmp(action_arg, "add"))
    {
        std::string type_arg;
        argstr = one_argument(argstr, type_arg);

        int mptype_mask = 0;
        if (!olc_parse_mprog_type(type_arg, mptype_mask))
        {
            send_to_char("Usage: progedit <mob|obj|room> <target> add <type> <arglist>\n", ch);
            return;
        }

        if (ch->desc->olc || ch->substate == SUB_RESTRICTED || ch->editor != nullptr)
        {
            send_to_char("You cannot start a MUDProg editor session right now.\n", ch);
            return;
        }

        smash_tilde(argstr);
        CREATE(target_prog, MPROG_DATA, 1);
        target_prog->type = mptype_mask;
        target_prog->triggered = false;
        target_prog->resetdelay = 0;
        target_prog->arglist = STRALLOC(argstr);
        target_prog->comlist = STRALLOC("");
        target_prog->next = nullptr;

        if (!*prog_head)
        {
            *prog_head = target_prog;
        }
        else
        {
            MPROG_DATA* tail = *prog_head;
            while (tail->next)
                tail = tail->next;
            tail->next = target_prog;
        }

        *progtypes_ptr |= mptype_mask;
    }
    else
    {
        int num = 1;
        if (!action_arg.empty())
        {
            if (!olc_format_parse_strict_int(action_arg, num) || num < 1)
            {
                send_to_char("MUDProg number must be a positive integer.\n", ch);
                return;
            }
        }

        int count = 0;
        for (MPROG_DATA* mp = *prog_head; mp; mp = mp->next)
        {
            if (++count == num)
            {
                target_prog = mp;
                break;
            }
        }

        if (!target_prog)
        {
            send_to_char("MUDProg not found on that target.\n", ch);
            return;
        }
    }

    olc_world_start_session(
        ch, target_prog, get_mudprog_schema(), &mudprog_olc_ops,
        OlcEditMode::MUDPROG_INLINE, "MUDProg",
        "Another builder is already editing that MUDProg.\n",
        owner_kind, owner_ptr);
}

void do_pedit(CHAR_DATA* ch, char* argument)
{
    if (!ch || !ch->desc || ch->desc->closing || ch->desc->write_failed)
        return;

    if (IS_NPC(ch))
    {
        send_to_char("Huh?\n", ch);
        return;
    }

    if (olc_block_if_crafting_menu(ch))
        return;

    std::string argstr = argument ? argument : "";
    if (ch->desc->olc && ch->desc->olc->mode == OlcEditMode::PLANET_INLINE)
    {
        if (argstr.empty())
        {
            olc_planet_edit_help(ch);
            return;
        }
        do_olc(ch, argument);
        return;
    }

    std::string arg1;
    one_argument(argstr, arg1);
    if (arg1.empty())
    {
        send_to_char("Usage: pedit <planet name|here>\n", ch);
        return;
    }

    PLANET_DATA* planet = olc_world_find_planet(ch, arg1);
    if (!planet)
    {
        send_to_char("No such planet.\n", ch);
        return;
    }

    olc_world_start_session(
        ch, planet, get_planet_schema(), &planet_olc_ops,
        OlcEditMode::PLANET_INLINE, "Planet",
        "Another builder is already editing that planet.\n");
}

void do_shedit(CHAR_DATA* ch, char* argument)
{
    if (!ch || !ch->desc || ch->desc->closing || ch->desc->write_failed)
        return;

    if (IS_NPC(ch))
    {
        send_to_char("Huh?\n", ch);
        return;
    }

    if (olc_block_if_crafting_menu(ch))
        return;

    std::string argstr = argument ? argument : "";
    if (ch->desc->olc && ch->desc->olc->mode == OlcEditMode::SHIP_INLINE)
    {
        if (argstr.empty())
        {
            olc_ship_edit_help(ch);
            return;
        }
        do_olc(ch, argument);
        return;
    }

    std::string arg1;
    one_argument(argstr, arg1);
    if (arg1.empty())
    {
        send_to_char("Usage: shedit <ship name>\n", ch);
        return;
    }

    SHIP_DATA* ship = get_ship(ch->game, argstr);
    if (!ship)
        ship = get_ship(ch->game, arg1);

    if (!ship)
    {
        send_to_char("No such ship.\n", ch);
        return;
    }

    olc_world_start_session(
        ch, ship, get_ship_schema(), &ship_olc_ops,
        OlcEditMode::SHIP_INLINE, "Ship",
        "Another builder is already editing that ship.\n");
}
