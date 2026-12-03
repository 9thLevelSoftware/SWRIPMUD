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
*		        Main structure manipulation module		   *
****************************************************************************/

#include <sys/types.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <limits>
#include <unordered_map>
#include <unordered_set>
#include "mud.h"

extern void trivia_remove_char( CHAR_DATA *ch );
extern void arena_cleanup_char( CHAR_DATA *ch );
extern void auction_cleanup_char( CHAR_DATA *ch );

struct SkillModState
{
    int base;
    int total_mod;
    int last_eff;
};

static std::unordered_map<PC_DATA *, std::unordered_map<int, SkillModState>> s_pcdata_skill_mods;

void handler_clear_pcdata_mods( PC_DATA *pcdata )
{
    if ( pcdata )
        s_pcdata_skill_mods.erase( pcdata );
}

static void apply_skill_modifier( CHAR_DATA *ch, int gsn, int mod, bool fAdd )
{
    if ( !ch || IS_NPC(ch) || !ch->pcdata || !IS_VALID_SN(gsn) )
        return;

    auto pc_it = s_pcdata_skill_mods.find( ch->pcdata );
    if ( pc_it != s_pcdata_skill_mods.end() )
    {
        auto sk_it = pc_it->second.find( gsn );
        if ( sk_it != pc_it->second.end() )
        {
            SkillModState &state = sk_it->second;
            if ( ch->pcdata->learned[gsn] != state.last_eff )
                state.base = UMAX( 0, state.base + (ch->pcdata->learned[gsn] - state.last_eff) );
            state.total_mod += mod;
            if ( state.total_mod == 0 )
            {
                ch->pcdata->learned[gsn] = state.base;
                pc_it->second.erase( sk_it );
                if ( pc_it->second.empty() )
                    s_pcdata_skill_mods.erase( pc_it );
            }
            else
            {
                int eff = URANGE( 1, state.base + state.total_mod, 100 );
                ch->pcdata->learned[gsn] = eff;
                state.last_eff = eff;
            }
            return;
        }
    }

    if ( ch->pcdata->learned[gsn] <= 0 )
        return;

    if ( fAdd )
    {
        if ( mod == 0 )
            return;
        SkillModState state;
        state.base = ch->pcdata->learned[gsn];
        state.total_mod = mod;
        state.last_eff = URANGE( 1, state.base + state.total_mod, 100 );
        ch->pcdata->learned[gsn] = state.last_eff;
        s_pcdata_skill_mods[ch->pcdata][gsn] = state;
    }
    else
    {
        ch->pcdata->learned[gsn] = URANGE( 1, ch->pcdata->learned[gsn] + mod, 100 );
    }
}

extern int		top_exit;
extern int		top_ed;
extern int		top_affect;
extern int		cur_qobjs;
extern int		cur_qchars;
extern CHAR_DATA *	gch_prev;
extern OBJ_DATA  *	gobj_prev;

CHAR_DATA	*cur_char;
ROOM_INDEX_DATA	*cur_room;
bool		 cur_char_died;
ch_ret		 global_retcode;

int		 cur_obj;
int		 cur_obj_serial;
bool		 cur_obj_extracted;
obj_ret		 global_objcode;

bool is_wizvis( CHAR_DATA *ch , CHAR_DATA *victim );

OBJ_DATA *group_object( OBJ_DATA *obj1, OBJ_DATA *obj2 );

void room_explode( OBJ_DATA *obj , CHAR_DATA *xch, ROOM_INDEX_DATA *room );
void room_explode_1( OBJ_DATA *obj , CHAR_DATA *xch, ROOM_INDEX_DATA *room , int blast, std::unordered_set<ROOM_INDEX_DATA*> &visited );

void  explode( OBJ_DATA *obj )
{
    ROOM_INDEX_DATA *room = NULL;
    OBJ_DATA *objcont = obj;

    if ( obj->armed_by && obj->armed_by[0] != '\0' )
    {
        CHAR_DATA *xch = NULL;
        bool held = FALSE;

        while ( objcont->in_obj && !objcont->carried_by )
            objcont = objcont->in_obj;

        for ( CHAR_DATA *ch_it = resolve_game_context( obj->game )->first_char; ch_it; ch_it = ch_it->next )
        {
            if ( !IS_NPC( ch_it ) && nifty_is_name( obj->armed_by, ch_it->name ) )
            {
                xch = ch_it;
                break;
            }
        }

        if ( objcont->carried_by )
        {
            act( AT_WHITE, "$p EXPLODES in $n's hands!", objcont->carried_by, obj, NULL, TO_ROOM );
            act( AT_WHITE, "$p EXPLODES in your hands!", objcont->carried_by, obj, NULL, TO_CHAR );
            room = objcont->carried_by->in_room;
            held = TRUE;
        }
        else if ( objcont->in_room )
        {
            room = objcont->in_room;
        }

        if ( room )
        {
            if ( !held )
            {
                echo_to_room( AT_BLOOD, room, str_printf("%s EXPLODES!\n", objcont->short_descr) );
            }
            else
            {
                echo_to_room( AT_BLOOD, room, str_printf("%s EXPLODES in %s's hands!\n", objcont->short_descr, objcont->carried_by->name) );
            }
            room_explode( obj, xch, room );
        }
    }

    if ( obj->in_obj )
    {
        OBJ_DATA *top = obj;
        while ( top->in_obj && !top->carried_by )
            top = top->in_obj;
        ROOM_INDEX_DATA *scrap_room = top->carried_by ? top->carried_by->in_room : top->in_room;
        if ( scrap_room )
        {
            obj_from_obj( obj );
            obj_to_room( obj, scrap_room );
            make_scraps( obj );
        }
        else
        {
            extract_obj( obj );
        }
    }
    else
    {
        make_scraps( obj );
    }
}

void room_explode( OBJ_DATA *obj, CHAR_DATA *xch, ROOM_INDEX_DATA *room )
{
    int blast = (int) (obj->value[1] / 500);
    std::unordered_set<ROOM_INDEX_DATA*> visited;
    room_explode_1( obj, xch, room, blast, visited );
}

void room_explode_1( OBJ_DATA *obj , CHAR_DATA *xch, ROOM_INDEX_DATA *room , int blast, std::unordered_set<ROOM_INDEX_DATA*> &visited )
{
    CHAR_DATA *rch;
    CHAR_DATA *rnext;
    OBJ_DATA  *robj;
    OBJ_DATA  *robj_next;
    int dam;

    if ( !room || !visited.insert(room).second )
        return;

    for ( rch = room->first_person ; rch ;  rch = rnext )
    {
        rnext = rch->next_in_room;
        act( AT_WHITE, "The shockwave from a massive explosion rips through your body!", rch, obj, NULL, TO_CHAR );
        dam = number_range ( obj->value[0] , obj->value[1] );
        damage( rch, rch , dam, TYPE_UNDEFINED );
        if ( !char_died(rch) )
        {
            if ( IS_NPC( rch ) )
            {
                if ( BV_IS_SET( rch->act , ACT_SENTINEL ) )
                {
                    rch->was_sentinel = rch->in_room;
                    BV_REMOVE_BIT( rch->act, ACT_SENTINEL );
                }
                if ( xch != NULL )
                {
                    bool xch_alive = false;
                    for ( CHAR_DATA *chk = resolve_game_context( room->game )->first_char; chk; chk = chk->next )
                    {
                        if ( chk == xch && !char_died(chk) )
                        {
                            xch_alive = true;
                            break;
                        }
                    }
                    if ( xch_alive )
                    {
                        start_hating( rch , xch );
                        start_hunting( rch , xch );
                    }
                }
            }
        }
    }

    for ( robj = room->first_content; robj; robj = robj_next )
    {
        robj_next = robj->next_content;
        if ( robj != obj && robj->item_type != ITEM_SPACECRAFT && robj->item_type != ITEM_SCRAPS
        && robj->item_type != ITEM_CORPSE_NPC && robj->item_type != ITEM_CORPSE_PC && robj->item_type != ITEM_DROID_CORPSE)
            make_scraps( robj );
    }

    /* other rooms */
    {
        EXIT_DATA *pexit;

        for ( pexit = room->first_exit; pexit; pexit = pexit->next )
        {
            if ( pexit->to_room && pexit->to_room != room )
            {
                if ( blast > 0 )
                {
                    int roomblast = blast - 1;
                    room_explode_1( obj, xch, pexit->to_room, roomblast, visited );
                }
                else
                {
                    echo_to_room( AT_WHITE, pexit->to_room , "You hear a loud EXPLOSION not to far from here." );
                }
            }
        }
    }
}

bool is_wizvis( CHAR_DATA *ch , CHAR_DATA *victim )
{
    if ( !IS_NPC(victim)
    &&   BV_IS_SET(victim->act, PLR_WIZINVIS)
    &&   get_trust( ch ) < victim->pcdata->wizinvis )
	return FALSE;
	
    return TRUE;
}

/*
 * Return how much exp a char has
 */
int get_exp( CHAR_DATA *ch , int ability )
{
    if ( ability >= MAX_ABILITY || ability < 0 )
      return 0;
    
    return ch->experience[ability];
}

/*
 * Calculate roughly how much experience a character is worth
 */
int get_exp_worth( CHAR_DATA *ch )
{
    int exp;

    exp = ch->skill_level[COMBAT_ABILITY] * ch->top_level * 50;
    exp += ch->max_hit * 2;
    exp -= (ch->armor-50) * 2;
    exp += ( ch->barenumdie * ch->baresizedie + GET_DAMROLL(ch) ) * 50;
    exp += GET_HITROLL(ch) * ch->top_level * 10;
    if ( IS_AFFECTED(ch, AFF_SANCTUARY) )
      exp += (int) ( exp * 1.5 );
    if ( IS_AFFECTED(ch, AFF_FIRESHIELD) )
      exp += (int) ( exp * 1.2 );
    if ( IS_AFFECTED(ch, AFF_SHOCKSHIELD) )
      exp += (int) ( exp * 1.2 );
    exp = URANGE( MIN_EXP_WORTH, exp, MAX_EXP_WORTH );

    return exp;
}

/*								-Thoric
 * Return how much experience is required for ch to get to a certain level
 */
int exp_level( sh_int level)
{
   int lvl;

   lvl = UMAX(0, level - 1);
  
   return ( lvl * lvl * 500 );
}

/*
 * Get what level ch is based on exp
 */
sh_int level_exp( CHAR_DATA *, int exp )
{
    sh_int low = 1, high = LEVEL_SUPREME;
    while ( low < high )
    {
	const sh_int mid = low + (high - low + 1) / 2;
	if ( exp_level(mid) <= exp )
	    low = mid;
	else
	    high = mid - 1;
    }
    return low;
}

/*
 * Retrieve a character's trusted level for permission checking.
 */
sh_int get_trust( CHAR_DATA *ch )
{
    if ( !ch )
       return 0;
/*
    if ( ch->desc ) 
      if ( ch->desc->original )
	ch = ch->desc->original;
*/
      if ( ch->trust != 0 )
  	return ch->trust;

    if ( IS_NPC(ch) && ch->top_level >= LEVEL_AVATAR )
	return LEVEL_AVATAR;

    if ( ch->top_level >= LEVEL_NEOPHYTE && IS_RETIRED( ch ) )
      return LEVEL_NEOPHYTE;

    return ch->top_level;
}


/*
 * Retrieve a character's age.
 */
sh_int get_age( CHAR_DATA *ch )
{
    if( IS_NPC(ch) )
      return 17;

    const long long played = ch->pcdata->played;
    const long long elapsed = current_time - ch->pcdata->logon;
    if ( elapsed > 0 && played > std::numeric_limits<long long>::max() - elapsed )
        return std::numeric_limits<sh_int>::max();
    if ( elapsed < 0 && played < std::numeric_limits<long long>::min() - elapsed )
        return std::numeric_limits<sh_int>::min();

    const long long age = 17 + ( played + elapsed ) / 1515800;
    return std::clamp<long long>( age, std::numeric_limits<sh_int>::min(),
                                 std::numeric_limits<sh_int>::max() );
}



/*
 * Retrieve character's current strength.
 */
sh_int get_curr_str( CHAR_DATA *ch )
{
    sh_int max;

/*  if (!IS_NPC(ch))
    {
      max  = 20 + race_table[ch->race].str_plus;
      max = UMIN(max,25);
    }
    else
*/  max  = 25;

    return URANGE( 3, ch->perm_str + ch->mod_str, max );
}



/*
 * Retrieve character's current intelligence.
 */
sh_int get_curr_int( CHAR_DATA *ch )
{
    sh_int max;

/*  if (!IS_NPC(ch))
    {
      max  = 20 + race_table[ch->race].int_plus;
      max = UMIN(max,25);
    }
    else
*/   max  = 25;

    return URANGE( 3, ch->perm_int + ch->mod_int, max );
}



/*
 * Retrieve character's current wisdom.
 */
sh_int get_curr_wis( CHAR_DATA *ch )
{
    sh_int max;

/*    if (!IS_NPC(ch))
    {
      max  = 20 + race_table[ch->race].wis_plus;
      max = UMIN(max,25);
    }
    else
*/    max  = 25;

    return URANGE( 3, ch->perm_wis + ch->mod_wis, max );
}



/*
 * Retrieve character's current dexterity.
 */
sh_int get_curr_dex( CHAR_DATA *ch )
{
    sh_int max;
/*  if (!IS_NPC(ch))
    {
      max  = 20 + race_table[ch->race].dex_plus;
      max = UMIN(max,25);
    }
    else
*/  max  = 25;

    return URANGE( 3, ch->perm_dex + ch->mod_dex, max );
}



/*
 * Retrieve character's current constitution.
 */
sh_int get_curr_con( CHAR_DATA *ch )
{
    sh_int max;
/*
    if (!IS_NPC(ch))
    {
      max  = 20 + race_table[ch->race].con_plus;
      max = UMIN(max,25);
    }
    else
*/  max  = 25;

    return URANGE( 3, ch->perm_con + ch->mod_con, max );

}

/*
 * Retrieve character's current charisma.
 */
sh_int get_curr_cha( CHAR_DATA *ch )
{
    sh_int max;
/*  if (!IS_NPC(ch))
    {
      max  = 20 + race_table[ch->race].cha_plus;
      max = UMIN(max,25);
    }
    else
*/    max  = 25;


    return URANGE( 3, ch->perm_cha + ch->mod_cha, max );
}

/*
 * Retrieve character's current luck.
 */
sh_int get_curr_lck( CHAR_DATA *ch )
{
    sh_int max;

/*  if (!IS_NPC(ch))
    {
      max  = 20 + race_table[ch->race].lck_plus;
      max = UMIN(max,25);
    }
    else
*/    max  = 25;


    return URANGE( 3, ch->perm_lck + ch->mod_lck, max );
}

sh_int get_curr_frc( CHAR_DATA *ch )
{
    sh_int max;
    if (!IS_NPC(ch))
    {
      max  = 20 + race_table[ch->race].frc_plus;
      max = UMIN(max,25);
    }
    else
      max  = 25;


    return URANGE( 0 , ch->perm_frc + ch->mod_frc, max );
}


/*
 * Retrieve a character's carry capacity.
 * Vastly reduced (finally) due to containers		-Thoric
 */
int can_carry_n( CHAR_DATA *ch )
{
    int penalty = 0;

    if ( !IS_NPC(ch) && get_trust(ch) >= LEVEL_IMMORTAL )
	return get_trust(ch)*200;

    if ( IS_NPC(ch) && ch->top_level >= 105 )
	return 1000;

    if ( get_eq_char(ch, WEAR_WIELD) )
      ++penalty;
    if ( get_eq_char(ch, WEAR_DUAL_WIELD) )
      ++penalty;
    if ( get_eq_char(ch, WEAR_MISSILE_WIELD) )
      ++penalty;
    if ( get_eq_char(ch, WEAR_HOLD) )
      ++penalty;
    if ( get_eq_char(ch, WEAR_SHIELD) )
      ++penalty;
    return URANGE(5, (ch->top_level+15)/5 + get_curr_dex(ch)-13 - penalty, 20);
}



/*
 * Retrieve a character's carry capacity.
 */
int can_carry_w( CHAR_DATA *ch )
{
    if ( !IS_NPC(ch) && get_trust(ch) >= LEVEL_IMMORTAL )
	return 1000000;

    if ( IS_NPC(ch) && ch->top_level >= 105 )
	return 1000000;

    return str_app[get_curr_str(ch)].carry;
}


/*
 * See if a player/mob can take a piece of prototype eq		-Thoric
 */
bool can_take_proto( CHAR_DATA *ch )
{
  if ( IS_IMMORTAL(ch) )
    return TRUE;
  else
  if ( IS_NPC(ch) && BV_IS_SET(ch->act, ACT_PROTOTYPE) )
    return TRUE;
  else
    return FALSE;
}


/*
 * See if a string is one of the names of an object.
 */
bool is_name(const char* str, const char* namelist)
{
    if (!str || !namelist)
        return FALSE;
    return is_name(std::string(str), std::string(namelist));
}

bool is_name_prefix(const char* str, const char* namelist)
{
    if (!str || !namelist)
        return FALSE;
    return is_name_prefix(std::string(str), std::string(namelist));
}

bool is_name(const std::string& str, const std::string& namelist)
{
    std::string list = namelist;
    std::string name;

    for (;;)
    {
        list = one_argument(list, name);
        if (name.empty())
            return FALSE;
        if (!str_cmp(str, name))
            return TRUE;
    }
}

bool is_name_prefix(const std::string& str, const std::string& namelist)
{
    std::string list = namelist;
    std::string name;

    for (;;)
    {
        list = one_argument(list, name);
        if (name.empty())
            return FALSE;
        if (!str_prefix(str, name))
            return TRUE;
    }
}

/*
 * See if a string is one of the names of an object.		-Thoric
 * Treats a dash as a word delimiter as well as a space
 */
bool is_name2(const char* str, const char* namelist)
{
    if (!str || !namelist)
        return FALSE;
    return is_name2(std::string(str), std::string(namelist));
}

bool is_name2_prefix(const char* str, const char* namelist)
{
    if (!str || !namelist)
        return FALSE;
    return is_name2_prefix(std::string(str), std::string(namelist));
}

bool is_name2(const std::string& str, const std::string& namelist)
{
    std::string list = namelist;
    std::string name;

    for (;;)
    {
        list = one_argument2(list, name);
        if (name.empty())
            return FALSE;
        if (!str_cmp(str, name))
            return TRUE;
    }
}

bool is_name2_prefix(const std::string& str, const std::string& namelist)
{
    std::string list = namelist;
    std::string name;

    for (;;)
    {
        list = one_argument2(list, name);
        if (name.empty())
            return FALSE;
        if (!str_prefix(str, name))
            return TRUE;
    }
}

/*								-Thoric
 * Checks if str is a name in namelist supporting multiple keywords
 */
bool nifty_is_name(const char* str, const char* namelist)
{
    if (!str || !namelist)
        return FALSE;
    return nifty_is_name(std::string(str), std::string(namelist));
}

bool nifty_is_name_prefix(const char* str, const char* namelist)
{
    if (!str || !namelist)
        return FALSE;
    return nifty_is_name_prefix(std::string(str), std::string(namelist));
}

bool nifty_is_name(const std::string& str, const std::string& namelist)
{
    std::string argument = str;
    std::string name;

    if (argument.empty())
        return FALSE;

    for (;;)
    {
        argument = one_argument2(argument, name);
        if (name.empty())
            return TRUE;
        if (!is_name2(name, namelist))
            return FALSE;
    }
}

bool nifty_is_name_prefix(const std::string& str, const std::string& namelist)
{
    std::string argument = str;
    std::string name;

    if (argument.empty())
        return FALSE;

    for (;;)
    {
        argument = one_argument2(argument, name);
        if (name.empty())
            return TRUE;
        if (!is_name2_prefix(name, namelist))
            return FALSE;
    }
}

/*
 * Apply or remove an affect to a character.
 */
static void remove_ris_affect( CHAR_DATA *ch, const AFFECT_DATA *removed, FLAG_SET &flags,
                               const FLAG_SET *inherent )
{
    const int bit = removed->modifier;
    if ( bit < 0 || ( inherent && BV_IS_SET( *inherent, bit ) ) )
        return;

    const int location = removed->location % REVERSE_APPLY;
    const auto supplies_flag = [location, bit]( const AFFECT_DATA *affect ) {
        return affect->location % REVERSE_APPLY == location && affect->modifier == bit;
    };

    for ( const AFFECT_DATA *affect = ch->first_affect; affect; affect = affect->next )
        if ( affect != removed && supplies_flag( affect ) )
            return;

    for ( const OBJ_DATA *obj = ch->first_carrying; obj; obj = obj->next_content )
    {
        if ( obj->wear_loc == WEAR_NONE )
            continue;
        for ( const AFFECT_DATA *affect = obj->first_affect; affect; affect = affect->next )
            if ( supplies_flag( affect ) )
                return;
        if ( obj->pIndexData )
            for ( const AFFECT_DATA *affect = obj->pIndexData->first_affect; affect; affect = affect->next )
                if ( supplies_flag( affect ) )
                    return;
    }

    BV_REMOVE_BIT( flags, bit );
}

void affect_modify( CHAR_DATA *ch, AFFECT_DATA *paf, bool fAdd )
{
    OBJ_DATA *wield;
    int mod;
    struct skill_type *skill;
    ch_ret retcode;

    mod = paf->modifier;

    if ( fAdd )
    {
        if (paf->bitvector != AFF_NONE)
	        BV_SET_BIT( ch->affected_by, paf->bitvector );
    }
    else
    {
        if (paf->bitvector != AFF_NONE)        
            BV_REMOVE_BIT( ch->affected_by, paf->bitvector );
        /*
        * might be an idea to have a duration removespell which returns
        * the spell after the duration... but would have to store
        * the removed spell's information somewhere...		-Thoric
        */
        if ( (paf->location % REVERSE_APPLY) == APPLY_REMOVESPELL )
            return;
        const MOB_INDEX_DATA *prototype = IS_NPC( ch ) ? ch->pIndexData : nullptr;
        const race_type *race = !IS_NPC( ch ) && ch->race >= 0 && ch->race < MAX_RACE
                                    ? &race_table[ch->race] : nullptr;
        switch( paf->location % REVERSE_APPLY )
        {
        case APPLY_AFFECT:        if ( mod >= 0 ) BV_REMOVE_BIT( ch->affected_by, mod );	return;
        case APPLY_RESISTANT:
            remove_ris_affect( ch, paf, ch->resistant, prototype ? &prototype->resistant : race ? &race->resist : nullptr );
            return;
        case APPLY_IMMUNE:
            remove_ris_affect( ch, paf, ch->immune, prototype ? &prototype->immune : nullptr );
            return;
        case APPLY_SUSCEPTIBLE:
            remove_ris_affect( ch, paf, ch->susceptible, prototype ? &prototype->susceptible : race ? &race->suscept : nullptr );
            return;
        case APPLY_WEARSPELL:	    /* affect only on wear */		return;
        case APPLY_REMOVE:	    if ( mod >= 0 ) BV_SET_BIT( ch->affected_by, mod );	return;
        }
        mod = 0 - mod;
    }

    switch ( paf->location % REVERSE_APPLY )
    {
    default:
	bug( "Affect_modify: unknown location %d.", paf->location );
	return;

    case APPLY_NONE:						break;
    case APPLY_NULL:						break;
    case APPLY_STR:           ch->mod_str		+= mod;	break;
    case APPLY_DEX:           ch->mod_dex		+= mod;	break;
    case APPLY_INT:           ch->mod_int		+= mod;	break;
    case APPLY_WIS:           ch->mod_wis		+= mod;	break;
    case APPLY_CON:	      ch->mod_con		+= mod;	break;
    case APPLY_CHA:	      ch->mod_cha		+= mod; break;
    case APPLY_LCK:	      ch->mod_lck		+= mod; break;
    case APPLY_SEX:
	ch->sex = (ch->sex+mod) % 3;
	if ( ch->sex < 0 )
	  ch->sex += 3;
	ch->sex = URANGE( 0, ch->sex, 2 );
	break;
    case APPLY_LEVEL:						break;
    case APPLY_AGE:						break;
    case APPLY_HEIGHT:	      ch->height		+= mod;	break;
    case APPLY_WEIGHT:	      ch->weight		+= mod;	break;
    case APPLY_MANA:          ch->max_mana		+= mod;	break;
    case APPLY_HIT:           ch->max_hit		+= mod;	break;
    case APPLY_MOVE:          ch->max_move		+= mod;	break;
    case APPLY_GOLD:						break;
    case APPLY_EXP:						break;
    case APPLY_AC:            ch->armor			+= mod;	break;
    case APPLY_HITROLL:       ch->hitroll		+= mod;	break;
    case APPLY_DAMROLL:       ch->damroll		+= mod;	break;
    case APPLY_SAVING_POISON: ch->saving_poison_death	+= mod;	break;
    case APPLY_SAVING_ROD:    ch->saving_wand		+= mod;	break;
    case APPLY_SAVING_PARA:   ch->saving_para_petri	+= mod;	break;
    case APPLY_SAVING_BREATH: ch->saving_breath		+= mod;	break;
    case APPLY_SAVING_SPELL:  ch->saving_spell_staff	+= mod;	break;
    case APPLY_AFFECT:        if ( mod >= 0 ) BV_SET_BIT( ch->affected_by, mod );	break;
    case APPLY_RESISTANT:     if ( mod >= 0 ) BV_SET_BIT( ch->resistant, mod );	break;
    case APPLY_IMMUNE:        if ( mod >= 0 ) BV_SET_BIT( ch->immune, mod );	break;
    case APPLY_SUSCEPTIBLE:   if ( mod >= 0 ) BV_SET_BIT( ch->susceptible, mod );	break;
    case APPLY_WEAPONSPELL:	/* see fight.c */		break;
    case APPLY_REMOVE:	      if ( mod >= 0 ) BV_REMOVE_BIT(ch->affected_by, mod);	break;

    case APPLY_FULL:
	if ( !IS_NPC(ch) && ch->pcdata )
	    ch->pcdata->condition[COND_FULL] =
		URANGE( 0, ch->pcdata->condition[COND_FULL] + mod, 48 );
	break;

    case APPLY_THIRST:
	if ( !IS_NPC(ch) && ch->pcdata )
	    ch->pcdata->condition[COND_THIRST] =
		URANGE( 0, ch->pcdata->condition[COND_THIRST] + mod, 48 );
	break;

    case APPLY_DRUNK:
	if ( !IS_NPC(ch) && ch->pcdata )
	    ch->pcdata->condition[COND_DRUNK] =
		URANGE( 0, ch->pcdata->condition[COND_DRUNK] + mod, 48 );
	break;

    case APPLY_BLOOD:
	if ( !IS_NPC(ch) && ch->pcdata )
	    ch->pcdata->condition[COND_BLOODTHIRST] =
		URANGE( 0, ch->pcdata->condition[COND_BLOODTHIRST] + mod, 48 );
	break;

    case APPLY_MENTALSTATE:
	ch->mental_state	= URANGE(-100, ch->mental_state + mod, 100);
	break;
    case APPLY_EMOTION:
	ch->emotional_state	= URANGE(-100, ch->emotional_state + mod, 100);
	break;

    case APPLY_STRIPSN:
	if ( IS_VALID_SN(mod) )
	  affect_strip( ch, mod );
	else
	  bug( "affect_modify: APPLY_STRIPSN invalid sn %d", mod );
	break;

/* spell cast upon wear/removal of an object	-Thoric */
    case APPLY_WEARSPELL:
    case APPLY_REMOVESPELL:
    {
	GameContext *game = resolve_game_context( ch->game );
	if ( !ch->in_room
	||   BV_IS_SET(ch->in_room->room_flags, ROOM_NO_MAGIC)
	||   BV_IS_SET(ch->immune, RIS_MAGIC)
	||   game->saving_char == ch		/* so save/quit doesn't trigger */
	||   game->loading_char == ch )	/* so loading doesn't trigger */
	   return;

	mod = abs(mod);
	if ( IS_VALID_SN(mod)
	&&  (skill=game->skill_table[mod]) != NULL
	&&   skill->type == SKILL_SPELL )
	   if ( (retcode=(*skill->spell_fun) ( mod, ch->skill_level[FORCE_ABILITY], ch, ch )) == rCHAR_DIED
	   ||   char_died(ch) )
	      return;
	break;
    }


/* skill apply types	-Thoric */

    case _RESERVED_APPLY_38: /* Reserved in saved affects; no active modifier. */ break;
    case APPLY_TRACK:    apply_skill_modifier( ch, gsn_track, mod, fAdd );     break;
    case APPLY_HIDE:     apply_skill_modifier( ch, gsn_hide, mod, fAdd );      break;
    case APPLY_STEAL:    apply_skill_modifier( ch, gsn_steal, mod, fAdd );     break;
    case APPLY_SNEAK:    apply_skill_modifier( ch, gsn_sneak, mod, fAdd );     break;
    case APPLY_PICK:     apply_skill_modifier( ch, gsn_pick_lock, mod, fAdd ); break;
    case APPLY_BACKSTAB: apply_skill_modifier( ch, gsn_backstab, mod, fAdd );  break;
    case APPLY_DETRAP:   apply_skill_modifier( ch, gsn_detrap, mod, fAdd );    break;
    case APPLY_DODGE:    apply_skill_modifier( ch, gsn_dodge, mod, fAdd );     break;
    case APPLY_PEEK:     apply_skill_modifier( ch, gsn_peek, mod, fAdd );      break;
    case APPLY_SCAN:     apply_skill_modifier( ch, gsn_scan, mod, fAdd );      break;
    case APPLY_GOUGE:    apply_skill_modifier( ch, gsn_gouge, mod, fAdd );     break;
    case APPLY_SEARCH:   apply_skill_modifier( ch, gsn_search, mod, fAdd );    break;
    case APPLY_DIG:      apply_skill_modifier( ch, gsn_dig, mod, fAdd );       break;
    case APPLY_MOUNT:    apply_skill_modifier( ch, gsn_mount, mod, fAdd );     break;
    case APPLY_DISARM:   apply_skill_modifier( ch, gsn_disarm, mod, fAdd );    break;
    case APPLY_KICK:     apply_skill_modifier( ch, gsn_kick, mod, fAdd );      break;
    case APPLY_PARRY:    apply_skill_modifier( ch, gsn_parry, mod, fAdd );     break;
    case APPLY_BASH:     apply_skill_modifier( ch, gsn_bash, mod, fAdd );      break;
    case APPLY_STUN:     apply_skill_modifier( ch, gsn_stun, mod, fAdd );      break;
    case APPLY_PUNCH:    apply_skill_modifier( ch, gsn_punch, mod, fAdd );     break;
    case APPLY_CLIMB:    apply_skill_modifier( ch, gsn_climb, mod, fAdd );     break;
    case APPLY_GRIP:     apply_skill_modifier( ch, gsn_grip, mod, fAdd );      break;
    case APPLY_SCRIBE:   apply_skill_modifier( ch, gsn_scribe, mod, fAdd );    break;
    case APPLY_BREW:     /* Reserved in saved affects; no active modifier. */ break;
    case APPLY_SNIPE:    apply_skill_modifier( ch, gsn_snipe, mod, fAdd );     break;
    }

    /*
     * Check for weapon wielding.
     * Guard against recursion (for weapons with affects).
     */
    if ( !IS_NPC( ch )
    &&   resolve_game_context( ch->game )->saving_char != ch
    && ( wield = get_eq_char( ch, WEAR_WIELD ) ) != NULL
    &&   get_obj_weight(wield) > str_app[get_curr_str(ch)].wield )
    {
	static int depth;

	if ( depth == 0 )
	{
	    depth++;
	    act( AT_ACTION, "You are too weak to wield $p any longer.", 
		ch, wield, NULL, TO_CHAR );
	    act( AT_ACTION, "$n stops wielding $p.", ch, wield, NULL, TO_ROOM );
	    unequip_char( ch, wield );
	    depth--;
	}
    }

    return;
}



/*
 * Give an affect to a char.
 */
void affect_to_char( CHAR_DATA *ch, AFFECT_DATA *paf )
{
    AFFECT_DATA *paf_new;

    if ( !ch )
    {
      bug( "Affect_to_char: NULL ch!" );
      return;
    }

    if ( !paf )
    {
      bug( "Affect_to_char: NULL paf!" );
      return;
    }

    CREATE( paf_new, AFFECT_DATA, 1 );
    LINK( paf_new, ch->first_affect, ch->last_affect, next, prev );
    paf_new->type	= paf->type;
    paf_new->duration	= paf->duration;
    paf_new->location	= paf->location;
    paf_new->modifier	= paf->modifier;
    paf_new->bitvector	= paf->bitvector;

    affect_modify( ch, paf_new, TRUE );
    return;
}


/*
 * Remove an affect from a char.
 */
void affect_remove( CHAR_DATA *ch, AFFECT_DATA *paf )
{
    if ( !ch->first_affect )
    {
	bug( "Affect_remove: no affect." );
	return;
    }

    affect_modify( ch, paf, FALSE );

    UNLINK( paf, ch->first_affect, ch->last_affect, next, prev );
    if ( paf->bitvector == AFF_WEAKEN )
	for ( const AFFECT_DATA *remaining = ch->first_affect; remaining; remaining = remaining->next )
	    if ( remaining->bitvector == AFF_WEAKEN )
	    {
		BV_SET_BIT(ch->affected_by, AFF_WEAKEN);
		break;
	    }
    DISPOSE( paf );
    return;
}

/*
 * Strip all affects of a given sn.
 */
void affect_strip( CHAR_DATA *ch, int sn )
{
    AFFECT_DATA *paf;
    AFFECT_DATA *paf_next;

    for ( paf = ch->first_affect; paf; paf = paf_next )
    {
	paf_next = paf->next;
	if ( paf->type == sn )
	    affect_remove( ch, paf );
    }

    return;
}



/*
 * Return true if a char is affected by a spell.
 */
bool is_affected( CHAR_DATA *ch, int sn )
{
    AFFECT_DATA *paf;

    for ( paf = ch->first_affect; paf; paf = paf->next )
	if ( paf->type == sn )
	    return TRUE;

    return FALSE;
}


/*
 * Add or enhance an affect.
 * Limitations put in place by Thoric, they may be high... but at least
 * they're there :)
 */
void affect_join( CHAR_DATA *ch, AFFECT_DATA *paf )
{
    AFFECT_DATA *paf_old;

    for ( paf_old = ch->first_affect; paf_old; paf_old = paf_old->next )
	if ( paf_old->type == paf->type )
	{
	    paf->duration = UMIN( 1000000, paf->duration + paf_old->duration );
	    if ( paf->modifier )
		paf->modifier = UMIN( 5000, paf->modifier + paf_old->modifier );
	    else
	        paf->modifier = paf_old->modifier;
	    affect_remove( ch, paf_old );
	    break;
	}

    affect_to_char( ch, paf );
    return;
}


/*
 * Move a char out of a room.
 */
void char_from_room( CHAR_DATA *ch )
{
    OBJ_DATA *obj;

    if ( !ch )
    {
	bug( "Char_from_room: NULL char." );
	return;
    }

    if ( !ch->in_room )
    {
	bug( "Char_from_room: NULL room: %s", ch->name );
	return;
    }

    if ( !IS_NPC(ch) && ch->in_room->area && ch->in_room->area->nplayer > 0 )
	--ch->in_room->area->nplayer;

    if ( ( obj = get_eq_char( ch, WEAR_LIGHT ) ) != NULL
    &&   obj->item_type == ITEM_LIGHT
    &&   obj->value[2] != 0
    &&   ch->in_room->light > 0 )
	--ch->in_room->light;

    UNLINK( ch, ch->in_room->first_person, ch->in_room->last_person,
		next_in_room, prev_in_room );
    ch->in_room      = NULL;
    ch->next_in_room = NULL;
    ch->prev_in_room = NULL;

    if ( !IS_NPC(ch)
    &&   get_timer( ch, TIMER_SHOVEDRAG ) > 0 )
	remove_timer( ch, TIMER_SHOVEDRAG );

    if (!IS_NPC(ch))
        gmcp_evt_room_change(ch);

    return;
}


/*
 * Move a char into a room.
 */
void char_to_room( CHAR_DATA *ch, ROOM_INDEX_DATA *pRoomIndex )
{
    OBJ_DATA *obj;
//  ROOM_INDEX_DATA *tRoomCheck;

    if ( !ch )
    {
        bug( "Char_to_room: NULL ch!" );
        return;
    }

//    tRoomCheck = get_room_index( pRoomIndex->vnum );
//  if( !pRoomIndex || !get_room_index( pRoomIndex->vnum ) )
    if( !pRoomIndex )    
    {
        bug( "%s: %s -> NULL room!  Putting char in limbo (%d)", __FUNCTION__, ch->name ? ch->name : "(null)", ROOM_VNUM_LIMBO );
        /*
        * This used to just return, but there was a problem with crashing
        * and I saw no reason not to just put the char in limbo.  -Narn
        */
        pRoomIndex = get_room_index( ROOM_VNUM_LIMBO );
        if ( !pRoomIndex )
        {
            bug( "%s: %s -> Limbo (%d) is also NULL!", __FUNCTION__, ch->name ? ch->name : "(null)", ROOM_VNUM_LIMBO );
            ch->in_room = NULL;
            return;
        }
    }

    ch->in_room		= pRoomIndex;
    LINK( ch, pRoomIndex->first_person, pRoomIndex->last_person,
    	      next_in_room, prev_in_room );

    if ( !IS_NPC(ch) && ch->in_room->area )
      if ( ++ch->in_room->area->nplayer > ch->in_room->area->max_players )
	ch->in_room->area->max_players = ch->in_room->area->nplayer;

    if ( ( obj = get_eq_char( ch, WEAR_LIGHT ) ) != NULL
    &&   obj->item_type == ITEM_LIGHT
    &&   obj->value[2] != 0 )
	++ch->in_room->light;

    if ( !IS_NPC(ch)
    &&    BV_IS_SET(ch->in_room->room_flags, ROOM_SAFE)
    &&    get_timer(ch, TIMER_SHOVEDRAG) <= 0 )
       add_timer( ch, TIMER_SHOVEDRAG, 10, NULL, 0 );  /*-30 Seconds-*/

    /*
     * Delayed Teleport rooms					-Thoric
     * Should be the last thing checked in this function
     */
    if ( BV_IS_SET( ch->in_room->room_flags, ROOM_TELEPORT )
    &&	 ch->in_room->tele_delay > 0 )
    {
	TELEPORT_DATA *tele;
	GameContext *game = resolve_game_context( ch->game );

	for ( tele = game->first_teleport; tele; tele = tele->next )
	  if ( tele->room == pRoomIndex )
	    break;

	if ( !tele )
	{
	    CREATE( tele, TELEPORT_DATA, 1 );
	    tele->game = ch->game;
	    LINK( tele, game->first_teleport, game->last_teleport, next, prev );
	    tele->room = pRoomIndex;
	    tele->timer = pRoomIndex->tele_delay;
	}
    }

    if (!IS_NPC(ch))
        gmcp_evt_room_change(ch);
    return;
}

/*
 * Give an obj to a char.
 */
static bool contains_equipment(const EquipmentSlots &equipment, const OBJ_DATA *obj)
{
    for (const auto &layers : equipment)
        if (std::find(layers.begin(), layers.end(), obj) != layers.end())
            return true;
    return false;
}

OBJ_DATA *obj_to_char(OBJ_DATA *obj, CHAR_DATA *ch, const EquipmentSlots *equipment)
{
    OBJ_DATA *otmp;
    OBJ_DATA *oret;
    bool grouped;
    int oweight;
    int onum;
    int wear_loc;
    FLAG_SET objflags;

    if ( !obj )
    {
        bug( "Obj_to_char: NULL obj." );
        return NULL;
    }

    if ( !ch )
    {
        bug( "Obj_to_char: NULL ch for obj vnum %d.", obj->pIndexData ? obj->pIndexData->vnum : 0 );
        extract_obj( obj );
        return NULL;
    }

    oret = obj;
    oweight = get_obj_weight( obj );
    onum = get_obj_number( obj );
    wear_loc = obj->wear_loc;
    objflags = obj->objflags;

    grouped = FALSE;

    if( IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
    {
        if( !IS_IMMORTAL( ch ) && ( !IS_NPC( ch ) || !BV_IS_SET( ch->act, ACT_PROTOTYPE ) ) )
        {
            ROOM_INDEX_DATA *drop_room = ch->in_room ? ch->in_room : get_room_index( ROOM_VNUM_LIMBO );
            return obj_to_room( obj, drop_room );
        }
    }

    if (!equipment || !contains_equipment(*equipment, obj))
      for ( otmp = ch->first_carrying; otmp; otmp = otmp->next_content )
	if ((!equipment || !contains_equipment(*equipment, otmp))
	    && (oret = group_object(otmp, obj)) == otmp)
	{
	    grouped = TRUE;
	    break;
	}

    if ( !grouped )
    {
	LINK( obj, ch->first_carrying, ch->last_carrying, next_content, prev_content );
	obj->carried_by	 		= ch;
	obj->in_room	 		= NULL;
	obj->in_obj	 		= NULL;
    }
    if (wear_loc == WEAR_NONE)
    {
	ch->carry_number	+= onum;
	ch->carry_weight	+= oweight;
    }
    else
    if ( !BV_IS_SET(objflags, ITEM_MAGIC) && wear_loc != WEAR_FLOATING )
	ch->carry_weight	+= oweight;
    gmcp_evt_char_stats(ch);
    return (oret ? oret : obj);
}



/*
 * Take an obj from its character.
 */
void obj_from_char( OBJ_DATA *obj )
{
    CHAR_DATA *ch;

    if ( ( ch = obj->carried_by ) == NULL )
    {
	bug( "Obj_from_char: null ch." );
	return;
    }

    if ( obj->wear_loc != WEAR_NONE )
	unequip_char( ch, obj );

    /* obj may drop during unequip... */
    if ( !obj->carried_by )
      return;

    UNLINK( obj, ch->first_carrying, ch->last_carrying, next_content, prev_content );

    if ( IS_OBJ_STAT( obj, ITEM_COVERING ) && obj->first_content )
	empty_obj( obj, NULL, NULL );

    obj->in_room	 = NULL;
    obj->carried_by	 = NULL;
    ch->carry_number	-= get_obj_number( obj );
    ch->carry_weight	-= get_obj_weight( obj );
    gmcp_evt_char_stats(ch);
    return;
}

int count_users(OBJ_DATA *obj)
{
    CHAR_DATA *fch;
    int count = 0;

    if (obj->in_room == NULL)
	return 0;

    for (fch = obj->in_room->first_person; fch != NULL; fch = fch->next_in_room)
	if (fch->on == obj)
	    count++;

    return count;
}


/*
 * Find the ac value of an obj, including position effect.
 */
int apply_ac( OBJ_DATA *obj, int iWear )
{
    if ( obj->item_type != ITEM_ARMOR )
	return 0;

    switch ( iWear )
    {
    case WEAR_BODY:	return 3 * obj->value[0];
    case WEAR_HEAD:	return 2 * obj->value[0];
    case WEAR_LEGS:	return 2 * obj->value[0];
    case WEAR_FEET:	return     obj->value[0];
    case WEAR_HANDS:	return     obj->value[0];
    case WEAR_ARMS:	return     obj->value[0];
    case WEAR_SHIELD:	return     obj->value[0];
    case WEAR_FINGER_L:	return     obj->value[0];
    case WEAR_FINGER_R: return     obj->value[0];
    case WEAR_NECK_1:	return     obj->value[0];
    case WEAR_NECK_2:	return     obj->value[0];
    case WEAR_ABOUT:	return 2 * obj->value[0];
    case WEAR_WAIST:	return     obj->value[0];
    case WEAR_WRIST_L:	return     obj->value[0];
    case WEAR_WRIST_R:	return     obj->value[0];
    case WEAR_HOLD:	return     obj->value[0];
    case WEAR_EYES:	return	   obj->value[0];
    }

    return 0;
}



/*
 * Find a piece of eq on a character.
 * Will pick the top layer if clothing is layered.		-Thoric
 */
OBJ_DATA *get_eq_char( CHAR_DATA *ch, int iWear )
{
    OBJ_DATA *obj, *maxobj = NULL;

    for ( obj = ch->first_carrying; obj; obj = obj->next_content )
	if ( obj->wear_loc == iWear )
	{
	    if ( !obj->pIndexData->layers )
		return obj;
	    else
	    if ( !maxobj
	    ||    obj->pIndexData->layers > maxobj->pIndexData->layers )
		maxobj = obj;
	}

    return maxobj;
}



/*
 * Equip a char with an obj.
 */
void equip_char( CHAR_DATA *ch, OBJ_DATA *obj, int iWear )
{
    AFFECT_DATA *paf;
    OBJ_DATA	*otmp;

    if ( !is_valid_wear_location( iWear ) )
    {
	bug( "Equip_char: invalid wear location %d.", iWear );
	return;
    }

    if ( (otmp=get_eq_char( ch, iWear )) != NULL
    &&   (!otmp->pIndexData->layers || !obj->pIndexData->layers) )
    {
	bug( "Equip_char: already equipped (%d).", iWear );
	return;
    }

    separate_obj(obj);	/* just in case */
    if ( ( IS_OBJ_STAT(obj, ITEM_ANTI_EVIL)    && IS_EVIL(ch)    )
    ||   ( IS_OBJ_STAT(obj, ITEM_ANTI_GOOD)    && IS_GOOD(ch)    )
    ||   ( IS_OBJ_STAT(obj, ITEM_ANTI_NEUTRAL) && IS_NEUTRAL(ch) ) )
    {
	/*
	 * Thanks to Morgenes for the bug fix here!
	 */
	GameContext *game = resolve_game_context( ch->game );
	if ( game->loading_char != ch )
	{
	   act( AT_MAGIC, "You are zapped by $p and drop it.", ch, obj, NULL, TO_CHAR );
	   act( AT_MAGIC, "$n is zapped by $p and drops it.",  ch, obj, NULL, TO_ROOM );
	}
	if ( obj->carried_by )
	   obj_from_char( obj );
	{
	   ROOM_INDEX_DATA *drop_room = ch->in_room ? ch->in_room : get_room_index( ROOM_VNUM_LIMBO );
	   obj = obj_to_room( obj, drop_room );
	}
	if ( obj )
	   oprog_zap_trigger( ch, obj );
	if ( game->loading_char != ch && game->saving_char != ch && ch->in_room && ch->game && BV_IS_SET(ch->game->get_sysdata()->save_flags, SV_ZAPDROP) && !char_died(ch) )
	    save_char_obj( ch );
	return;
    }

    ch->armor      	-= apply_ac( obj, iWear );
    obj->wear_loc	 = iWear;

    ch->carry_number	-= get_obj_number( obj );
    if ( BV_IS_SET( obj->objflags, ITEM_MAGIC ) || obj->wear_loc == WEAR_FLOATING )
      ch->carry_weight  -= get_obj_weight( obj );

    for ( paf = obj->pIndexData->first_affect; paf; paf = paf->next )
	affect_modify( ch, paf, TRUE );
    for ( paf = obj->first_affect; paf; paf = paf->next )
	affect_modify( ch, paf, TRUE );

    if ( obj->item_type == ITEM_LIGHT
    &&   obj->value[2] != 0
    &&   ch->in_room )
	++ch->in_room->light;
    
    gmcp_evt_char_stats(ch);
    return;
}



/*
 * Unequip a char with an obj.
 */
void unequip_char( CHAR_DATA *ch, OBJ_DATA *obj )
{
    AFFECT_DATA *paf;

    if ( obj->wear_loc == WEAR_NONE )
    {
	bug( "Unequip_char: already unequipped." );
	return;
    }

    ch->carry_number	+= get_obj_number( obj );
    if ( BV_IS_SET( obj->objflags, ITEM_MAGIC ) || obj->wear_loc == WEAR_FLOATING )
      ch->carry_weight  += get_obj_weight( obj );

    ch->armor		+= apply_ac( obj, obj->wear_loc );
    obj->wear_loc	 = -1;

    for ( paf = obj->pIndexData->first_affect; paf; paf = paf->next )
	affect_modify( ch, paf, FALSE );
    if ( obj->carried_by )
      for ( paf = obj->first_affect; paf; paf = paf->next )
	affect_modify( ch, paf, FALSE );

    if ( !obj->carried_by )
      return;

    if ( obj->item_type == ITEM_LIGHT
    &&   obj->value[2] != 0
    &&   ch->in_room
    &&   ch->in_room->light > 0 )
	--ch->in_room->light;
    
    gmcp_evt_char_stats(ch);
    return;
}



/*
 * Count occurrences of an obj in a list.
 */
int count_obj_list( OBJ_INDEX_DATA *pObjIndex, OBJ_DATA *list )
{
    OBJ_DATA *obj;
    int nMatch;

    nMatch = 0;
    for ( obj = list; obj; obj = obj->next_content )
	if ( obj->pIndexData == pObjIndex )
	    nMatch++;

    return nMatch;
}



/*
 * Move an obj out of a room.
 */
void	write_corpses	args( ( CHAR_DATA *ch, const std::string& name ) );

int falling;

void obj_from_room( OBJ_DATA *obj )
{
    ROOM_INDEX_DATA *in_room;

    if ( ( in_room = obj->in_room ) == NULL )
    {
	bug( "obj_from_room: NULL." );
	return;
    }

    UNLINK( obj, in_room->first_content, in_room->last_content,
    		 next_content, prev_content );

    if ( IS_OBJ_STAT( obj, ITEM_COVERING ) && obj->first_content )
	empty_obj( obj, NULL, obj->in_room );

    if (obj->item_type == ITEM_FIRE)
	  obj->in_room->light = UMAX( 0, obj->in_room->light - obj->count );

    obj->carried_by   = NULL;
    obj->in_obj	      = NULL;
    obj->in_room      = NULL;
    if ( obj->pIndexData->vnum == OBJ_VNUM_CORPSE_PC && falling == 0
    &&   obj->short_descr && strlen(obj->short_descr) > 14 )
      write_corpses( NULL, obj->short_descr+14 );
    return;
}


/*
 * Move an obj into a room.
 */
OBJ_DATA *obj_to_room( OBJ_DATA *obj, ROOM_INDEX_DATA *pRoomIndex )
{
    OBJ_DATA *otmp, *oret;
    sh_int count;
    sh_int item_type;

    if ( !obj )
        return NULL;

    if ( !pRoomIndex )
    {
        bug( "Obj_to_room: NULL pRoomIndex for obj vnum %d.", obj->pIndexData ? obj->pIndexData->vnum : 0 );
        pRoomIndex = get_room_index( ROOM_VNUM_LIMBO );
        if ( !pRoomIndex )
        {
            extract_obj( obj );
            return NULL;
        }
    }

    count = obj->count;
    item_type = obj->item_type;

    for ( otmp = pRoomIndex->first_content; otmp; otmp = otmp->next_content )
	if ( (oret = group_object(otmp, obj)) == otmp )
	{
	    obj = oret;
	    break;
	}
    if ( !otmp )
    {
	LINK( obj, pRoomIndex->first_content, pRoomIndex->last_content,
		   next_content, prev_content );
	obj->in_room = pRoomIndex;
	obj->carried_by = NULL;
	obj->in_obj = NULL;
    }
    if (item_type == ITEM_FIRE)
      pRoomIndex->light += count;
    falling++;
    obj_fall( obj, FALSE );
    falling--;
    if ( !obj_extracted(obj) && obj->pIndexData && obj->pIndexData->vnum == OBJ_VNUM_CORPSE_PC && falling == 0
    &&   obj->short_descr && strlen(obj->short_descr) > 14 )
      write_corpses( NULL, obj->short_descr+14 );
    return obj;
}



/*
 * Move an object into an object.
 */
static CHAR_DATA *container_weight_carrier( OBJ_DATA *container )
{
    while ( container->in_obj )
        container = container->in_obj;
    return container->wear_loc == WEAR_FLOATING ? NULL : container->carried_by;
}

OBJ_DATA *obj_to_obj( OBJ_DATA *obj, OBJ_DATA *obj_to )
{
    OBJ_DATA *otmp, *oret;

    if ( !obj || !obj_to )
    {
        bug( "Obj_to_obj: NULL %s.", !obj ? "obj" : "obj_to" );
        return NULL;
    }

    if ( obj == obj_to )
    {
	bug( "Obj_to_obj: trying to put object inside itself: vnum %d", obj->pIndexData->vnum );
	return obj;
    }
    CHAR_DATA *carrier = container_weight_carrier(obj_to);
    if ( obj->carried_by != carrier )
    {
       if ( obj->carried_by )
	 obj->carried_by->carry_weight -= get_obj_weight( obj );
       if ( carrier )
           carrier->carry_weight += get_obj_weight( obj );
    }

    for ( otmp = obj_to->first_content; otmp; otmp = otmp->next_content )
	if ( (oret=group_object( otmp, obj )) == otmp )
	    return oret;

    LINK( obj, obj_to->first_content, obj_to->last_content,
    	       next_content, prev_content );
    obj->in_obj				 = obj_to;
    obj->in_room			 = NULL;
    obj->carried_by			 = NULL;

    return obj;
}


/*
 * Move an object out of an object.
 */
void obj_from_obj( OBJ_DATA *obj )
{
    OBJ_DATA *container = obj->in_obj;
    if ( !container )
    {
	bug( "Obj_from_obj: null obj_from." );
	return;
    }

    const int weight = get_obj_weight(obj);
    UNLINK( obj, container->first_content, container->last_content,
    		 next_content, prev_content );

    obj->in_obj       = NULL;
    obj->in_room      = NULL;
    obj->carried_by   = NULL;

    if ( CHAR_DATA *carrier = container_weight_carrier(container) )
	carrier->carry_weight -= weight;

    if ( IS_OBJ_STAT( obj, ITEM_COVERING ) && obj->first_content )
	empty_obj( obj, container, NULL );
}



/*
 * Extract an obj from the world.
 */
void extract_obj( OBJ_DATA *obj )
{
    OBJ_DATA *obj_content;

    if ( !obj )
    {
	bug( "extract_obj: !obj" );
	return;
    }

    if ( obj_extracted(obj) )
    {
	bug( "extract_obj: obj %d already extracted!", obj->pIndexData->vnum );
	return;
    }

    GameContext *game = resolve_game_context( obj->game );
    if ( game->auction && game->auction->item == obj )
    {
	CHAR_DATA *buyer = game->auction->buyer;
	CHAR_DATA *seller = game->auction->seller;
	int bet = game->auction->bet;

	game->auction->item = NULL;
	game->auction->seller = NULL;
	game->auction->buyer = NULL;
	game->auction->bet = 0;
	game->auction->going = 0;
	game->auction->pulse = 0;
	game->auction->starting = 0;

	if ( buyer && buyer != seller && !char_died( buyer ) )
	{
	    buyer->gold += bet;
	    send_to_char( "Your money has been returned.\n", buyer );
	}
	talk_auction( str_printf( "Sale of %s has been cancelled.",
	    obj->short_descr ? obj->short_descr : "an item" ) );
    }

    olc_invalidate_target( obj, "Your OLC target object was extracted; OLC session aborted.\n" );
    craft_on_obj_extracted( obj );

    if ( obj->item_type == ITEM_PORTAL )
      remove_portal( obj );

    if ( obj->carried_by )
	obj_from_char( obj );
    else
    if ( obj->in_room )
	obj_from_room( obj );
    else
    if ( obj->in_obj )
	obj_from_obj( obj );

    while ( ( obj_content = obj->last_content ) != NULL )
      extract_obj( obj_content );

    {
	AFFECT_DATA *paf;
	AFFECT_DATA *paf_next;

	for ( paf = obj->first_affect; paf; paf = paf_next )
	{
	    paf_next    = paf->next;
	    DISPOSE( paf );
	}
	obj->first_affect = obj->last_affect = NULL;
    }

    {
	EXTRA_DESCR_DATA *ed;
	EXTRA_DESCR_DATA *ed_next;

	for ( ed = obj->first_extradesc; ed; ed = ed_next )
	{
	    ed_next = ed->next;
	    olc_invalidate_target( ed, "Your object extra description was removed; editing aborted.\n" );
	    STRFREE( ed->description );
	    STRFREE( ed->keyword     );
	    DISPOSE( ed );
	    --top_ed;
	}
	obj->first_extradesc = obj->last_extradesc = NULL;
    }

    if ( obj == gobj_prev )
      gobj_prev		= obj->prev;

    UNLINK( obj, game->first_object, game->last_object, next, prev );
    /* shove onto extraction queue */
    queue_extracted_obj( obj );

    obj->pIndexData->count -= obj->count;
    numobjsloaded -= obj->count;
    --physicalobjects;
    if ( obj->serial == cur_obj )
    {
	cur_obj_extracted = TRUE;
	if ( global_objcode == rNONE )
	  global_objcode = rOBJ_EXTRACTED;
    }
    return;
}



/*
 * Extract a char from the world.
 */
void extract_char( CHAR_DATA *ch, bool fPull )
{
    CHAR_DATA *wch;
    OBJ_DATA *obj;
    std::string buf;
    ROOM_INDEX_DATA *location;

    if ( !ch )
    {
    	bug( "Extract_char: NULL ch." );
	return;		/* who removed this line? */
    }

    if ( ch == supermob )
    {
	bug( "Extract_char: ch == supermob!" );
	return;
    }

    if ( char_died(ch) )
    {
	bug( "extract_char: %s already died!", ch->name ? ch->name : "(null)" );
	return;
    }

    if ( fPull )
    {
	if ( ch == cur_char )
	  cur_char_died = TRUE;
	/* shove onto extraction queue */
	queue_extracted_char( ch, TRUE );
    }

    GameContext *game = resolve_game_context( ch->game );
    for ( SHIP_DATA *ship = game->first_ship; ship; ship = ship->next )
    {
	if ( ship->ch == ch )
	    ship->ch = NULL;
    }

    if ( gch_prev == ch )
      gch_prev = ch->prev;

    if ( fPull )
	die_follower( ch );

    stop_fighting( ch, TRUE );

    if ( ch->in_room && BV_IS_SET(ch->in_room->room_flags, ROOM_ARENA) )
    {
        ch->hit = ch->max_hit;
        ch->mana = ch->max_mana;
        ch->move = ch->max_move;
        gmcp_evt_char_vitals(ch);
    }

    if ( ch->mount )
    {
	BV_REMOVE_BIT( ch->mount->act, ACT_MOUNTED );
	ch->mount = NULL;
	ch->position = POS_STANDING;
    }

    if ( IS_NPC(ch) )
	for ( wch = game->first_char; wch; wch = wch->next )
	{
	   if ( wch->mount == ch )
	   {
		wch->mount = NULL;
		wch->position = POS_STANDING;
	   }
	    if ( wch->pcdata && wch->pcdata->pet == ch )
	    {
		wch->pcdata->pet = NULL;
		if ( ch->in_room && wch->in_room == ch->in_room )
		    act( AT_SOCIAL, "You mourn for the loss of $N.",
			wch, NULL, ch, TO_CHAR );
	    }
	}
    BV_REMOVE_BIT( ch->act, ACT_MOUNTED );

    while ( (obj = ch->last_carrying) != NULL )
	extract_obj( obj );

    if ( ch->in_room )
	char_from_room( ch );

    if ( !fPull )
    {
	location = NULL;

	if ( !location )
  	  location = get_room_index( wherehome( ch ) );

	if ( !location )
	  location = get_room_index( 1 );

	char_to_room( ch, location );

	act( AT_MAGIC, "$n appears from some strange swirling mists!", ch, NULL, NULL, TO_ROOM );
        ch->position = POS_RESTING;
	return;
    }

    if ( IS_NPC(ch) )
    {
	if ( ch->pIndexData )
	    --ch->pIndexData->count;
	--nummobsloaded;
    }

    if ( game->quitting_char == ch ) game->quitting_char = NULL;
    if ( game->loading_char == ch )  game->loading_char = NULL;
    if ( game->saving_char == ch )   game->saving_char = NULL;

    if ( ch->desc && ch->desc->original && BV_IS_SET(ch->act, ACT_POLYMORPHED))
        do_revert( ch, "" );

    if ( ch->desc && ch->desc->original )
	    do_return( ch, "" );

    if( ch->switched && ch->switched->desc )
        do_return( ch->switched, "" );    

    trivia_remove_char( ch );
    arena_cleanup_char( ch );
    auction_cleanup_char( ch );

    bool in_char_list = false;
    for ( wch = game->first_char; wch; wch = wch->next )
    {
	if ( wch == ch )
	    in_char_list = true;
	if ( wch->reply == ch )
	    wch->reply = NULL;
	if ( wch->retell == ch )
	    wch->retell = NULL;
	if ( wch->questgiver == ch )
	    wch->questgiver = NULL;
	if ( wch->switched == ch )
	    wch->switched = NULL;
    }

    olc_invalidate_target( ch, "Your OLC target mobile was extracted; OLC session aborted.\n" );

    if ( in_char_list )
    {
	UNLINK( ch, game->first_char, game->last_char, next, prev );
	ch->next = NULL;
	ch->prev = NULL;
    }

    if ( ch->desc )
    {
	if ( ch->desc->character != ch )
	    bug( "Extract_char: char's descriptor points to another char" );
	else
	{
	    if ( ch->desc->olc )
		olc_abort_descriptor( ch->desc );
	    ch->desc->character = NULL;
	    close_socket( ch->desc, FALSE );
	    ch->desc = NULL;
	}
    }

    return;
}


/*
 * Find a char in the room.
 */
CHAR_DATA *get_char_room(CHAR_DATA *ch, const std::string& argument_in)
{
    std::string argument = argument_in;
    std::string arg;
    CHAR_DATA *rch;
    int number, count, vnum;

    if (!ch || !ch->in_room)
        return NULL;

    number = number_argument(argument, arg);

    if (!str_cmp(arg, "self"))
        return ch;

    if (get_trust(ch) >= LEVEL_SAVIOR && is_number(arg))
        vnum = strtoi(arg);
    else
        vnum = -1;

    count = 0;

    for (rch = ch->in_room->first_person; rch; rch = rch->next_in_room)
        if (can_see(ch, rch)
        && ((((rch->name && nifty_is_name(arg, rch->name))
           || (!IS_NPC(rch) && rch->pcdata && rch->pcdata->title && nifty_is_name(arg, rch->pcdata->title)))
        || (IS_NPC(rch) && rch->pIndexData && vnum == rch->pIndexData->vnum))))
        {
            if (number == 0 && !IS_NPC(rch))
                return rch;
            else if (++count == number)
                return rch;
        }

    if (vnum != -1)
        return NULL;

    /* If we didn't find an exact match, run through the list of characters
       again looking for prefix matching, ie gu == guard.
       Added by Narn, Sept/96
    */
    count = 0;
    for (rch = ch->in_room->first_person; rch; rch = rch->next_in_room)
    {
        if (!can_see(ch, rch)
        || ((!rch->name || !nifty_is_name_prefix(arg, rch->name))
        && (IS_NPC(rch)
        || (!IS_NPC(rch) && (!rch->pcdata || !rch->pcdata->title || !nifty_is_name_prefix(arg, rch->pcdata->title))))))
            continue;

        if (number == 0 && !IS_NPC(rch))
            return rch;
        else if (++count == number)
            return rch;
    }

    return NULL;
}


/*
 * Find a char in the world.
 */
CHAR_DATA *get_char_world(CHAR_DATA *ch, const std::string& argument_in)
{
    std::string argument = argument_in;
    std::string arg;
    CHAR_DATA *wch;
    int number, count, vnum;

    if (!ch)
        return NULL;

    number = number_argument(argument, arg);
    count = 0;

    if (!str_cmp(arg, "self"))
        return ch;

    /*
     * Allow reference by vnum for saints+            -Thoric
     */
    if (get_trust(ch) >= LEVEL_SAVIOR && is_number(arg))
        vnum = strtoi(arg);
    else
        vnum = -1;

    /* check the room for an exact match */
    if (ch->in_room)
    {
        for (wch = ch->in_room->first_person; wch; wch = wch->next_in_room)
            if (((wch->name && nifty_is_name(arg, wch->name))
            || (IS_NPC(wch) && wch->pIndexData && vnum == wch->pIndexData->vnum)) && is_wizvis(ch, wch))
            {
                if (number == 0 && !IS_NPC(wch))
                    return wch;
                else if (++count == number)
                    return wch;
            }
    }

    count = 0;

    /* check the world for an exact match */
    GameContext *game = resolve_game_context( ch->game );
    for (wch = game->first_char; wch; wch = wch->next)
        if (((wch->name && nifty_is_name(arg, wch->name))
        || (IS_NPC(wch) && wch->pIndexData && vnum == wch->pIndexData->vnum)) && is_wizvis(ch, wch))
        {
            if (number == 0 && !IS_NPC(wch))
                return wch;
            else if (++count == number)
                return wch;
        }

    /* bail out if looking for a vnum match */
    if (vnum != -1)
        return NULL;

    /*
     * If we didn't find an exact match, check the room for
     * for a prefix match, ie gu == guard.
     * Added by Narn, Sept/96
     */
    count = 0;
    if (ch->in_room)
    {
        for (wch = ch->in_room->first_person; wch; wch = wch->next_in_room)
        {
            if (!wch->name || !nifty_is_name_prefix(arg, wch->name))
                continue;
            if (number == 0 && !IS_NPC(wch) && is_wizvis(ch, wch))
                return wch;
            else if (++count == number && is_wizvis(ch, wch))
                return wch;
        }
    }

    /*
     * If we didn't find a prefix match in the room, run through the full list
     * of characters looking for prefix matching, ie gu == guard.
     * Added by Narn, Sept/96
     */
    count = 0;
    for (wch = game->first_char; wch; wch = wch->next)
    {
        if (!wch->name || !nifty_is_name_prefix(arg, wch->name))
            continue;
        if (number == 0 && !IS_NPC(wch) && is_wizvis(ch, wch))
            return wch;
        else if (++count == number && is_wizvis(ch, wch))
            return wch;
    }

    return NULL;
}



/*
 * Find some object with a given index data.
 * Used by area-reset 'P', 'T' and 'H' commands.
 */
OBJ_DATA *get_obj_type( OBJ_INDEX_DATA *pObjIndex )
{
    OBJ_DATA *obj;
    GameContext *game = resolve_game_context( pObjIndex ? pObjIndex->game : nullptr );

    for ( obj = game->last_object; obj; obj = obj->prev )
	if ( obj->pIndexData == pObjIndex )
	    return obj;

    return NULL;
}


/*
 * Find an obj in a list.
 */
OBJ_DATA *get_obj_list(CHAR_DATA *ch, const std::string& argument, OBJ_DATA *list)
{
    std::string arg;
    OBJ_DATA *obj;
    int number;
    int count;

    if (!ch)
        return NULL;

    number = number_argument(argument, arg);
    count = 0;

    for (obj = list; obj; obj = obj->next_content)
        if (can_see_obj(ch, obj) && obj->name && nifty_is_name(arg, obj->name))
            if ((count += obj->count) >= number)
                return obj;

    /* If we didn't find an exact match, run through the list of objects
       again looking for prefix matching, ie swo == sword.
       Added by Narn, Sept/96
    */
    count = 0;
    for (obj = list; obj; obj = obj->next_content)
        if (can_see_obj(ch, obj) && obj->name && nifty_is_name_prefix(arg, obj->name))
            if ((count += obj->count) >= number)
                return obj;

    return NULL;
}

/*
 * Find an obj in a list...going the other way            -Thoric
 */
OBJ_DATA *get_obj_list_rev(CHAR_DATA *ch, const std::string& argument, OBJ_DATA *list)
{
    std::string arg;
    OBJ_DATA *obj;
    int number;
    int count;

    if (!ch)
        return NULL;

    number = number_argument(argument, arg);
    count = 0;

    for (obj = list; obj; obj = obj->prev_content)
        if (can_see_obj(ch, obj) && obj->name && nifty_is_name(arg, obj->name))
            if ((count += obj->count) >= number)
                return obj;

    /* If we didn't find an exact match, run through the list of objects
       again looking for prefix matching, ie swo == sword.
       Added by Narn, Sept/96
    */
    count = 0;
    for (obj = list; obj; obj = obj->prev_content)
        if (can_see_obj(ch, obj) && obj->name && nifty_is_name_prefix(arg, obj->name))
            if ((count += obj->count) >= number)
                return obj;

    return NULL;
}



/*
 * Find an obj in player's inventory.
 */
OBJ_DATA *get_obj_carry(CHAR_DATA *ch, const std::string& argument)
{
    std::string arg;
    OBJ_DATA *obj;
    int number, count, vnum;

    if (!ch)
        return NULL;

    number = number_argument(argument, arg);

    if (get_trust(ch) >= LEVEL_SAVIOR && is_number(arg))
        vnum = strtoi(arg);
    else
        vnum = -1;

    count = 0;
    for (obj = ch->last_carrying; obj; obj = obj->prev_content)
        if (obj->wear_loc == WEAR_NONE
        &&  can_see_obj(ch, obj)
        && ((obj->name && nifty_is_name(arg, obj->name)) || (obj->pIndexData && obj->pIndexData->vnum == vnum)))
            if ((count += obj->count) >= number)
                return obj;

    if (vnum != -1)
        return NULL;

    /* If we didn't find an exact match, run through the list of objects
       again looking for prefix matching, ie swo == sword.
       Added by Narn, Sept/96
    */
    count = 0;
    for (obj = ch->last_carrying; obj; obj = obj->prev_content)
        if (obj->wear_loc == WEAR_NONE
        &&  can_see_obj(ch, obj)
        &&  obj->name && nifty_is_name_prefix(arg, obj->name))
            if ((count += obj->count) >= number)
                return obj;

    return NULL;
}



/*
 * Find an obj in player's equipment.
 */
OBJ_DATA *get_obj_wear(CHAR_DATA *ch, const std::string& argument)
{
    std::string arg;
    OBJ_DATA *obj;
    int number, count, vnum;

    if (!ch)
    {
        bug("get_obj_wear: null ch");
        return NULL;
    }

    number = number_argument(argument, arg);

    if (get_trust(ch) >= LEVEL_SAVIOR && is_number(arg))
        vnum = strtoi(arg);
    else
        vnum = -1;

    count = 0;
    for (obj = ch->last_carrying; obj; obj = obj->prev_content)
        if (obj->wear_loc != WEAR_NONE
        &&  can_see_obj(ch, obj)
        && ((obj->name && nifty_is_name(arg, obj->name)) || (obj->pIndexData && obj->pIndexData->vnum == vnum)))
            if (++count == number)
                return obj;

    if (vnum != -1)
        return NULL;

    /* If we didn't find an exact match, run through the list of objects
       again looking for prefix matching, ie swo == sword.
       Added by Narn, Sept/96
    */
    count = 0;
    for (obj = ch->last_carrying; obj; obj = obj->prev_content)
        if (obj->wear_loc != WEAR_NONE
        &&  can_see_obj(ch, obj)
        &&  obj->name && nifty_is_name_prefix(arg, obj->name))
            if (++count == number)
                return obj;

    return NULL;
}



/*
 * Find an obj in the room or in inventory.
 */
OBJ_DATA *get_obj_here(CHAR_DATA *ch, const std::string& argument)
{
    OBJ_DATA *obj;

    if (!ch || !ch->in_room)
        return NULL;

    obj = get_obj_list_rev(ch, argument, ch->in_room->last_content);
    if (obj)
        return obj;

    if ((obj = get_obj_carry(ch, argument)) != NULL)
        return obj;

    if ((obj = get_obj_wear(ch, argument)) != NULL)
        return obj;

    return NULL;
}



/*
 * Find an obj in the world.
 */
OBJ_DATA *get_obj_world(CHAR_DATA *ch, const std::string& argument)
{
    std::string arg;
    OBJ_DATA *obj;
    int number, count, vnum;

    if (!ch)
        return NULL;

    if ((obj = get_obj_here(ch, argument)) != NULL)
        return obj;

    number = number_argument(argument, arg);

    /*
     * Allow reference by vnum for saints+            -Thoric
     */
    if (get_trust(ch) >= LEVEL_SAVIOR && is_number(arg))
        vnum = strtoi(arg);
    else
        vnum = -1;

    count = 0;
    GameContext *game = resolve_game_context( ch->game );
    for (obj = game->first_object; obj; obj = obj->next)
        if (can_see_obj(ch, obj) && ((obj->name && nifty_is_name(arg, obj->name))
        ||  (obj->pIndexData && vnum == obj->pIndexData->vnum)))
            if ((count += obj->count) >= number)
                return obj;

    /* bail out if looking for a vnum */
    if (vnum != -1)
        return NULL;

    /* If we didn't find an exact match, run through the list of objects
       again looking for prefix matching, ie swo == sword.
       Added by Narn, Sept/96
    */
    count = 0;
    for (obj = game->first_object; obj; obj = obj->next)
        if (can_see_obj(ch, obj) && obj->name && nifty_is_name_prefix(arg, obj->name))
            if ((count += obj->count) >= number)
                return obj;

    return NULL;
}


/*
 * How mental state could affect finding an object		-Thoric
 * Used by get/drop/put/quaff/recite/etc
 * Increasingly freaky based on mental state and drunkeness
 */
bool ms_find_obj( CHAR_DATA *ch )
{
    int ms = ch->mental_state;
    int drunk = IS_NPC(ch) ? 0 : ch->pcdata->condition[COND_DRUNK];
    char *t;

    /*
     * we're going to be nice and let nothing weird happen unless
     * you're a tad messed up
     */
    drunk = UMAX( 1, drunk );
    if ( abs(ms) + (drunk/3) < 30 )
	return FALSE;
    if ( (number_percent() + (ms < 0 ? 15 : 5))> abs(ms)/2 + drunk/4 )
	return FALSE;
    if ( ms > 15 )	/* range 1 to 20 */
	switch( number_range( UMAX(1, (ms/5-15)), (ms+4) / 5 ) )
	{
	    default:
	    case  1: t="As you reach for it, you forgot what it was...\n";					break;
	    case  2: t="As you reach for it, something inside stops you...\n";				break;
	    case  3: t="As you reach for it, it seems to move out of the way...\n";				break;
	    case  4: t="You grab frantically for it, but can't seem to get a hold of it...\n";		break;
	    case  5: t="It disappears as soon as you touch it!\n";						break;
	    case  6: t="You would if it would stay still!\n";							break;
	    case  7: t="Whoa!  It's covered in blood!  Ack!  Ick!\n";						break;
	    case  8: t="Wow... trails!\n";									break;
	    case  9: t="You reach for it, then notice the back of your hand is growing something!\n";		break;
	    case 10: t="As you grasp it, it shatters into tiny shards which bite into your flesh!\n";		break;
	    case 11: t="What about that huge dragon flying over your head?!?!?\n";				break;
	    case 12: t="You stratch yourself instead...\n";							break;
	    case 13: t="You hold the universe in the palm of your hand!\n";					break;
	    case 14: t="You're too scared.\n";								break;
	    case 15: t="Your mother smacks your hand... 'NO!'\n";						break;
	    case 16: t="Your hand grasps the worse pile of revoltingness than you could ever imagine!\n";	break;
	    case 17: t="You stop reaching for it as it screams out at you in pain!\n";			break;
	    case 18: t="What about the millions of burrow-maggots feasting on your arm?!?!\n";		break;
	    case 19: t="That doesn't matter anymore... you've found the true answer to everything!\n";	break;
	    case 20: t="A supreme entity has no need for that.\n";						break;
	}
    else
    {
	int sub = URANGE(1, abs(ms)/2 + drunk, 60);
	switch( number_range( 1, sub/10 ) )
	{
	    default:
	    case  1: t="In just a second...\n";				break;
	    case  2: t="You can't find that...\n";					break;
	    case  3: t="It's just beyond your grasp...\n";				break;
	    case  4: t="...but it's under a pile of other stuff...\n";		break;
	    case  5: t="You go to reach for it, but pick your nose instead.\n";	break;
	    case  6: t="Which one?!?  I see two... no three...\n";			break;
	}
    }
    send_to_char( t, ch );
    return TRUE;
}


/*
 * Generic get obj function that supports optional containers.	-Thoric
 * currently only used for "eat" and "quaff".
 */
OBJ_DATA *find_obj( CHAR_DATA *ch, const std::string& argument, bool carryonly )
{
    std::string arg1;
    std::string arg2;
    std::string argstr = argument;
    OBJ_DATA *obj;

    if ( !ch )
        return NULL;

    argstr = one_argument( argstr, arg1 );
    one_argument( argstr, arg2 );

    if ( !str_cmp( arg2, "from" )
    &&   !argstr.empty() )
	one_argument( argstr, arg2 );

    if ( arg2.empty() )
    {
	if ( carryonly && ( obj = get_obj_carry( ch, arg1 ) ) == NULL )
	{
	    send_to_char( "You do not have that item.\n", ch );
	    return NULL;
	}
	else
	if ( !carryonly && ( obj = get_obj_here( ch, arg1 ) ) == NULL )
	{
	    act( AT_PLAIN, "I see no $T here.", ch, NULL, arg1, TO_CHAR );
	    return NULL;
	}
	return obj;
    }
    else
    {
	OBJ_DATA *container;
	
	if ( carryonly
	&& ( container = get_obj_carry( ch, arg2 ) ) == NULL
	&& ( container = get_obj_wear( ch, arg2 ) ) == NULL )
	{
	    send_to_char( "You do not have that item.\n", ch );
	    return NULL;
	}
	if ( !carryonly && ( container = get_obj_here( ch, arg2 ) ) == NULL )
	{
	    act( AT_PLAIN, "I see no $T here.", ch, NULL, arg2, TO_CHAR );
	    return NULL;
	}
	
	if ( !IS_OBJ_STAT(container, ITEM_COVERING )
	&&    IS_SET(container->value[1], CONT_CLOSED) )
	{
	    act( AT_PLAIN, "The $d is closed.", ch, NULL, container->name, TO_CHAR );
	    return NULL;
	}

	obj = get_obj_list( ch, arg1, container->first_content );
	if ( !obj )
	    act( AT_PLAIN, IS_OBJ_STAT(container, ITEM_COVERING) ?
		"I see nothing like that beneath $p." :
		"I see nothing like that in $p.",
		ch, container, NULL, TO_CHAR );
	return obj;
    }
    return NULL;
}

OBJ_DATA *find_obj( CHAR_DATA *ch, char *argument, bool carryonly )
{
    if ( !ch || !argument )
        return NULL;
    return find_obj( ch, std::string(argument), carryonly );
}

int get_obj_number( OBJ_DATA *obj )
{
    return obj->count;
}


/*
 * Return weight of an object, including weight of contents.
 */
int get_obj_weight( OBJ_DATA *obj )
{
    int weight;

    weight = obj->count * obj->weight;
    for ( obj = obj->first_content; obj; obj = obj->next_content )
	weight += get_obj_weight( obj );

    return weight;
}



/*
 * True if room is dark.
 */
bool room_is_dark( ROOM_INDEX_DATA *pRoomIndex )
{
    if ( !pRoomIndex )
    {
	bug( "room_is_dark: NULL pRoomIndex" );
	return TRUE;
    }

    if ( pRoomIndex->light > 0 )
	return FALSE;

    if ( BV_IS_SET(pRoomIndex->room_flags, ROOM_DARK) )
	return TRUE;

    if ( pRoomIndex->sector_type == SECT_INSIDE
    ||   pRoomIndex->sector_type == SECT_CITY )
	return FALSE;

    if ( weather_info.sunlight == SUN_SET
    ||   weather_info.sunlight == SUN_DARK )
	return TRUE;

    return FALSE;
}



/*
 * True if room is private.
 */
bool room_is_private( CHAR_DATA *ch , ROOM_INDEX_DATA *pRoomIndex )
{
    CHAR_DATA *rch;
    int count;

    if ( !ch )
    {
	bug( "room_is_private: NULL ch" );
      return FALSE; 
    }
    
    if ( !pRoomIndex )
    {
	bug( "room_is_private: NULL pRoomIndex" );
	return FALSE;
    }
    
    if ( BV_IS_SET(pRoomIndex->room_flags, ROOM_PLR_HOME) && ch->plr_home != pRoomIndex)
        return TRUE; 
    
    count = 0;

    for ( rch = pRoomIndex->first_person; rch; rch = rch->next_in_room )
	count++;

    if ( BV_IS_SET(pRoomIndex->room_flags, ROOM_PRIVATE)  && count >= 2 )
	return TRUE;

    if ( BV_IS_SET(pRoomIndex->room_flags, ROOM_SOLITARY) && count >= 1 )
	return TRUE;
    if (ch->top_level == LEVEL_SUPREME ? 0: (pRoomIndex->vnum == IMP_ROOM1?1:(pRoomIndex->vnum == IMP_ROOM2?1:0)))
      return TRUE;
    return FALSE;
}



/*
 * True if char can see victim.
 */
bool can_see( CHAR_DATA *ch, CHAR_DATA *victim )
{
    if (!victim)
       return FALSE;

    if ( victim->position == POS_FIGHTING || victim->position < POS_SLEEPING )
       return TRUE;

    if ( !ch )
    {
      if ( IS_AFFECTED(victim, AFF_INVISIBLE)
      ||   IS_AFFECTED(victim, AFF_HIDE)
      ||   BV_IS_SET(victim->act, PLR_WIZINVIS) ) 
	return FALSE;
      else
	return TRUE;
    }

    if ( ch == victim )
	return TRUE;

    if ( !IS_NPC(victim)
    &&   BV_IS_SET(victim->act, PLR_WIZINVIS)
    &&   get_trust( ch ) < victim->pcdata->wizinvis )
	return FALSE;

    if ( victim->position == POS_FIGHTING || victim->position < POS_SLEEPING )
       return TRUE;

    if ( victim->position == POS_FIGHTING || victim->position < POS_SLEEPING )
       return TRUE;

    /* SB */
    if ( IS_NPC(victim)   
    &&   BV_IS_SET(victim->act, ACT_MOBINVIS)
    &&   get_trust( ch ) < victim->mobinvis )
        return FALSE;

    if ( !IS_IMMORTAL(ch) && !IS_NPC(victim) && !victim->desc 
    &&    get_timer(victim, TIMER_RECENTFIGHT) > 0
    &&  (!victim->switched || !IS_AFFECTED(victim->switched, AFF_POSSESS)) )
	return FALSE;

    if ( !IS_NPC(ch) && BV_IS_SET(ch->act, PLR_HOLYLIGHT) )
	return TRUE;
	
    /* The miracle cure for blindness? -- Altrag */
    if ( !IS_AFFECTED(ch, AFF_TRUESIGHT) )
    {
	if ( IS_AFFECTED(ch, AFF_BLIND) )
	  return FALSE;

	if ( room_is_dark( ch->in_room ) && !IS_AFFECTED(ch, AFF_INFRARED) )
	  return FALSE;

	if ( IS_AFFECTED(victim, AFF_INVISIBLE)
	&&  !IS_AFFECTED(ch, AFF_DETECT_INVIS) )
	  return FALSE;

	if ( IS_AFFECTED(victim, AFF_HIDE)
	&&   !IS_AFFECTED(ch, AFF_DETECT_HIDDEN)
	&&   !victim->fighting )
        {
          if ( ch->race == RACE_DEFEL && victim->race == RACE_DEFEL )
            return TRUE;
          return FALSE;
        }
        
          
    }

    return TRUE;
}



/*
 * True if char can see obj.
 */
bool can_see_obj( CHAR_DATA *ch, OBJ_DATA *obj )
{
    if ( !obj || !ch )
        return FALSE;

    if ( !IS_NPC(ch) && BV_IS_SET(ch->act, PLR_HOLYLIGHT) )
	return TRUE;
	
    if ( IS_OBJ_STAT( obj, ITEM_BURRIED ) )
	return FALSE;

    if ( IS_AFFECTED( ch, AFF_TRUESIGHT ) )
        return TRUE;

    if ( IS_AFFECTED( ch, AFF_BLIND ) )
	return FALSE;

    if ( IS_OBJ_STAT(obj, ITEM_HIDDEN) )
	return FALSE;
/*
    if ( ( !obj->description || obj->description[0] == '\0' ) && !BV_IS_SET(ch->act, PLR_HOLYLIGHT) && !IS_NPC(ch) )
        return FALSE;
*/
    if ( obj->item_type == ITEM_LIGHT && obj->value[2] != 0 )
	return TRUE;

    if ( room_is_dark( ch->in_room ) && !IS_AFFECTED(ch, AFF_INFRARED) )
	return FALSE;

    if ( IS_OBJ_STAT(obj, ITEM_INVIS)
    &&   !IS_AFFECTED(ch, AFF_DETECT_INVIS) )
	return FALSE;

    return TRUE;
}



/*
 * True if char can drop obj.
 */
bool can_drop_obj( CHAR_DATA *ch, OBJ_DATA *obj )
{
    if ( !IS_OBJ_STAT(obj, ITEM_NODROP) )
	return TRUE;

    if ( !IS_NPC(ch) && get_trust(ch) >= LEVEL_IMMORTAL )
	return TRUE;

    if ( IS_NPC(ch) && ch->pIndexData->vnum == MOB_VNUM_SUPERMOB )
	return TRUE;

    return FALSE;
}


/*
 * Return ascii name of an item type.
 */
const std::string item_type_name( OBJ_DATA *obj )
{
    if ( obj->item_type < 1 || obj->item_type > MAX_ITEM_TYPE )
    {
	bug( "Item_type_name: unknown type %d.", obj->item_type );
	return "(unknown)";
    }

    return get_flag_name(o_types, obj->item_type, ITEMTYPE_MAX + 1);
}



/*
 * Return ascii name of an affect location.
 */
const std::string affect_loc_name( int location )
{
    switch ( location )
    {
    case APPLY_NONE:		return "none";
    case APPLY_STR:		return "strength";
    case APPLY_DEX:		return "dexterity";
    case APPLY_INT:		return "intelligence";
    case APPLY_WIS:		return "wisdom";
    case APPLY_CON:		return "constitution";
    case APPLY_CHA:		return "charisma";
    case APPLY_LCK:		return "luck";
    case APPLY_SEX:		return "sex";
    case APPLY_LEVEL:		return "level";
    case APPLY_AGE:		return "age";
    case APPLY_MANA:		return "mana";
    case APPLY_HIT:		return "hp";
    case APPLY_MOVE:		return "moves";
    case APPLY_GOLD:		return "gold";
    case APPLY_EXP:		return "experience";
    case APPLY_AC:		return "armor class";
    case APPLY_HITROLL:		return "hit roll";
    case APPLY_DAMROLL:		return "damage roll";
    case APPLY_SAVING_POISON:	return "save vs poison";
    case APPLY_SAVING_ROD:	return "save vs rod";
    case APPLY_SAVING_PARA:	return "save vs paralysis";
    case APPLY_SAVING_BREATH:	return "save vs breath";
    case APPLY_SAVING_SPELL:	return "save vs spell";
    case APPLY_HEIGHT:		return "height";
    case APPLY_WEIGHT:		return "weight";
    case APPLY_AFFECT:		return "affected_by";
    case APPLY_RESISTANT:	return "resistant";
    case APPLY_IMMUNE:		return "immune";
    case APPLY_SUSCEPTIBLE:	return "susceptible";
    case APPLY_BACKSTAB:	return "backstab";
    case APPLY_PICK:		return "pick";
    case APPLY_TRACK:		return "track";
    case APPLY_STEAL:		return "steal";
    case APPLY_SNEAK:		return "sneak";
    case APPLY_HIDE:		return "hide";
    case _RESERVED_APPLY_38:	return "reserved_palm";
    case APPLY_DETRAP:		return "detrap";
    case APPLY_DODGE:		return "dodge";
    case APPLY_PEEK:		return "peek";
    case APPLY_SCAN:		return "scan";
    case APPLY_GOUGE:		return "gouge";
    case APPLY_SEARCH:		return "search";
    case APPLY_MOUNT:		return "mount";
    case APPLY_DISARM:		return "disarm";
    case APPLY_KICK:		return "kick";
    case APPLY_PARRY:		return "parry";
    case APPLY_BASH:		return "bash";
    case APPLY_STUN:		return "stun";
    case APPLY_PUNCH:		return "punch";
    case APPLY_CLIMB:		return "climb";
    case APPLY_GRIP:		return "grip";
    case APPLY_SCRIBE:		return "scribe";
    case APPLY_BREW:		return "reserved_brew";
    case APPLY_WEAPONSPELL:	return "weapon spell";
    case APPLY_WEARSPELL:	return "wear spell";
    case APPLY_REMOVESPELL:	return "remove spell";
    case APPLY_MENTALSTATE:	return "mental state";
    case APPLY_EMOTION:		return "emotional state";
    case APPLY_STRIPSN:		return "dispel";
    case APPLY_REMOVE:		return "remove";
    case APPLY_DIG:		return "dig";
    case APPLY_FULL:		return "hunger";
    case APPLY_THIRST:		return "thirst";
    case APPLY_DRUNK:		return "drunk";
    case APPLY_BLOOD:		return "blood";
    case APPLY_SNIPE:		return "snipe";
    }

    bug( "Affect_location_name: unknown location %d.", location );
    return "(unknown)";
}



/*
 * Return ascii name of extra flags vector.
 */
const std::string extra_bit_name( FLAG_SET extra_flags )
{
    return bitset_to_string(extra_flags, obj_flag_table,
                             ITEM_FIRST,
                             ITEM_MAX);    
}

/*
 * Return ascii name of magic flags vector. - Scryn
 */
const std::string magic_bit_name( FLAG_SET magic_flags )
{
    return bitset_to_string(magic_flags, obj_flag_table,
                             ITEM_MAGIC_FLAG_FIRST,
                             ITEM_MAGIC_FLAG_MAX);
//    return flag_bit_name(magic_flags, obj_flag_table); 
//    static char buf[512];

//    buf[0] = '\0';
//    if ( magic_flags & ITEM_RETURNING     ) STRAPP( buf, " returning"     );
//      return ( buf[0] != '\0' ) ? buf+1 : (char *) "none";
}

/*
 * Set off a trap (obj) upon character (ch)			-Thoric
 */
ch_ret spring_trap( CHAR_DATA *ch, OBJ_DATA *obj )
{
      int dam;
      int typ;
      int lev;
      std::string txt;
      std::string buf;
      ch_ret retcode;

      typ = obj->value[1];
      lev = obj->value[2];

      retcode = rNONE;
 
      switch(typ)
      {
       default:
	 txt = "hit by a trap";					break;
       case TRAP_TYPE_POISON_GAS:
	 txt = "surrounded by a green cloud of gas";		break;
       case TRAP_TYPE_POISON_DART:
	 txt = "hit by a dart";					break;
       case TRAP_TYPE_POISON_NEEDLE:
	 txt = "pricked by a needle";				break;
       case TRAP_TYPE_POISON_DAGGER:
	 txt = "stabbed by a dagger";				break;
       case TRAP_TYPE_POISON_ARROW:
	 txt = "struck with an arrow";				break;
       case TRAP_TYPE_BLINDNESS_GAS:
	 txt = "surrounded by a red cloud of gas";		break;
       case TRAP_TYPE_SLEEPING_GAS:
	 txt = "surrounded by a yellow cloud of gas";		break;
       case TRAP_TYPE_FLAME:
	 txt = "struck by a burst of flame";			break;
       case TRAP_TYPE_EXPLOSION:
	 txt = "hit by an explosion";				break;
       case TRAP_TYPE_ACID_SPRAY:
	 txt = "covered by a spray of acid";			break;
       case TRAP_TYPE_ELECTRIC_SHOCK:
	 txt = "suddenly shocked";				break;
       case TRAP_TYPE_BLADE:
	 txt = "sliced by a razor sharp blade";			break;
       case TRAP_TYPE_SEX_CHANGE:
	 txt = "surrounded by a mysterious aura";		break;
      }

      dam = number_range( obj->value[2], obj->value[2] * 2);
      buf = str_printf("You are %s!", txt.c_str() );
      act( AT_HITME, buf.c_str(), ch, NULL, NULL, TO_CHAR );
      buf = str_printf("$n is %s.", txt.c_str() );
      act( AT_ACTION, buf.c_str(), ch, NULL, NULL, TO_ROOM );
      --obj->value[0];
      if ( obj->value[0] <= 0 )
	extract_obj( obj );
      switch(typ)
      {
       default:
       case TRAP_TYPE_POISON_DART:
       case TRAP_TYPE_POISON_NEEDLE:
       case TRAP_TYPE_POISON_DAGGER:
       case TRAP_TYPE_POISON_ARROW:
	 /* hmm... why not use spell_poison() here? */
	 retcode = obj_cast_spell( gsn_poison, lev, ch, ch, NULL );
	 if ( retcode == rNONE )
	   retcode = damage( ch, ch, dam, TYPE_UNDEFINED );
	 break;
       case TRAP_TYPE_POISON_GAS:
	 retcode = obj_cast_spell( gsn_poison, lev, ch, ch, NULL );
	 break;
       case TRAP_TYPE_BLINDNESS_GAS:
	 retcode = obj_cast_spell( gsn_blindness, lev, ch, ch, NULL );
	 break;
       case TRAP_TYPE_SLEEPING_GAS:
	 retcode = obj_cast_spell( skill_lookup("sleep"), lev, ch, ch, NULL );
	 break;
       case TRAP_TYPE_ACID_SPRAY:
	 retcode = obj_cast_spell( skill_lookup("acid blast"), lev, ch, ch, NULL );
	 break;
       case TRAP_TYPE_SEX_CHANGE:
	 retcode = obj_cast_spell( skill_lookup("change sex"), lev, ch, ch, NULL );
	 break;
       case TRAP_TYPE_FLAME:
       case TRAP_TYPE_EXPLOSION:
	 retcode = obj_cast_spell( gsn_fireball, lev, ch, ch, NULL );
	 break;
       case TRAP_TYPE_ELECTRIC_SHOCK:
       case TRAP_TYPE_BLADE:
	 retcode = damage( ch, ch, dam, TYPE_UNDEFINED );
      }
      return retcode;
}

/*
 * Check an object for a trap					-Thoric
 */
ch_ret check_for_trap( CHAR_DATA *ch, OBJ_DATA *obj, int flag )
{
  OBJ_DATA *check;
  OBJ_DATA *check_next;
  ch_ret    retcode;

  if ( !ch || !obj || !obj->first_content )
    return rNONE;

  retcode = rNONE;

  for ( check = obj->first_content; check; check = check_next )
  {
    check_next = check->next_content;
    if ( check->item_type == ITEM_TRAP
    &&   IS_SET(check->value[3], flag) )
    {
      retcode = spring_trap( ch, check );
      if ( retcode != rNONE || char_died(ch) || obj_extracted(obj) )
	return retcode;
      if ( check_next && (obj_extracted(check_next) || check_next->in_obj != obj) )
	break;
    }
  }
  return retcode;
}

/*
 * Check the room for a trap					-Thoric
 */
ch_ret check_room_for_traps( CHAR_DATA *ch, int flag )
{
    OBJ_DATA *check;
    OBJ_DATA *check_next;
    ROOM_INDEX_DATA *room;
    ch_ret    retcode;
  
    retcode = rNONE;

    if ( !ch )
      return rERROR;
    if ( !ch->in_room || !ch->in_room->first_content )
      return rNONE;
    
    room = ch->in_room;
    for ( check = room->first_content; check; check = check_next )
    {
        check_next = check->next_content;
        if ( check->item_type == ITEM_LANDMINE && flag == TRAP_ENTER_ROOM )
        {
            explode (check);
            return char_died(ch) ? rCHAR_DIED : rNONE; 
        }
	else if ( check->item_type == ITEM_TRAP
	&&   IS_SET(check->value[3], flag) )
	{
	   retcode = spring_trap( ch, check );
	   if ( retcode != rNONE || char_died(ch) || ch->in_room != room )
	     return retcode;
	   if ( check_next && (obj_extracted(check_next) || check_next->in_room != room) )
	     break;
	}
    }
    return retcode;
}

/*
 * return TRUE if an object contains a trap			-Thoric
 */
bool is_trapped( OBJ_DATA *obj )
{
    OBJ_DATA *check;

    if ( !obj->first_content )
      return FALSE;

    for ( check = obj->first_content; check; check = check->next_content )
      if ( check->item_type == ITEM_TRAP )
	return TRUE;

    return FALSE;
}

/*
 * If an object contains a trap, return the pointer to the trap	-Thoric
 */
OBJ_DATA *get_trap( OBJ_DATA *obj )
{
    OBJ_DATA *check;

    if ( !obj->first_content )
      return NULL;

    for ( check = obj->first_content; check; check = check->next_content )
      if ( check->item_type == ITEM_TRAP )
	return check;

    return NULL;
}

/*
 * Remove an exit from a room					-Thoric
 */
void extract_exit( ROOM_INDEX_DATA *room, EXIT_DATA *pexit )
{
    UNLINK( pexit, room->first_exit, room->last_exit, next, prev );
    if ( pexit->rexit )
      pexit->rexit->rexit = NULL;
    if (pexit->keyword)
        STRFREE( pexit->keyword );
    if (pexit->description) 
        STRFREE( pexit->description );
    DISPOSE( pexit );
}

/*
 * Remove a room
 */

/*
 * clean out a room (leave list pointers intact )		-Thoric
 */
void clean_room( ROOM_INDEX_DATA *room )
{
   EXTRA_DESCR_DATA	*ed, *ed_next;
   EXIT_DATA		*pexit, *pexit_next;
   MPROG_DATA		*mprog, *mprog_next;
   MPROG_ACT_LIST	*mpact, *mpact_next;

   if ( !room )
     return;

   if ( room->description )
     STRFREE( room->description );
   if ( room->name )
     STRFREE( room->name );
   for ( ed = room->first_extradesc; ed; ed = ed_next )
   {
	ed_next = ed->next;
	if ( ed->description )
	  STRFREE( ed->description );
	if ( ed->keyword )
	  STRFREE( ed->keyword );
	DISPOSE( ed );
	top_ed--;
   }
   room->first_extradesc	= NULL;
   room->last_extradesc		= NULL;
   for ( pexit = room->first_exit; pexit; pexit = pexit_next )
   {
	pexit_next = pexit->next;
	if ( pexit->rexit )
	  pexit->rexit->rexit = NULL;
	if ( pexit->keyword )
	  STRFREE( pexit->keyword );
	if ( pexit->description )
	  STRFREE( pexit->description );
	DISPOSE( pexit );
	top_exit--;
   }
   room->first_exit = NULL;
   room->last_exit = NULL;
   for ( mprog = room->mudprogs; mprog; mprog = mprog_next )
   {
	mprog_next = mprog->next;
	invalidate_mprog_editors( mprog );
	if ( mprog->arglist )
	  STRFREE( mprog->arglist );
	if ( mprog->comlist )
	  STRFREE( mprog->comlist );
	DISPOSE( mprog );
   }
   room->mudprogs = NULL;
   room->progtypes = 0;
   for ( mpact = room->mpact; mpact; mpact = mpact_next )
   {
	mpact_next = mpact->next;
	if ( mpact->buf )
	  STR_DISPOSE( mpact->buf );
	DISPOSE( mpact );
   }
   room->mpact = NULL;
   room->mpactnum = 0;
   if ( room->map )
     DISPOSE( room->map );
   room->room_flags.reset();
   room->sector_type = 0;
   room->light = 0;
}

/*
 * clean out an object (index) (leave list pointers intact )	-Thoric
 */
void clean_obj( OBJ_INDEX_DATA *obj )
{
	AFFECT_DATA *paf;
	AFFECT_DATA *paf_next;
	EXTRA_DESCR_DATA *ed;
	EXTRA_DESCR_DATA *ed_next;
	MPROG_DATA *mprog, *mprog_next;

	if ( !obj )
	  return;

	if ( obj->name )
	  STRFREE( obj->name );
	if ( obj->short_descr )
	  STRFREE( obj->short_descr );
	if ( obj->description )
	  STRFREE( obj->description );
	if ( obj->action_desc )
	  STRFREE( obj->action_desc );
	obj->item_type		= 0;
	obj->level		= 0;
	obj->layers		= 0;
	obj->objflags.reset();
	obj->wear_flags.reset();
	obj->trig_flags.reset();
	obj->count		= 0;
	obj->weight		= 0;
	obj->cost		= 0;
	obj->value[0]		= 0;
	obj->value[1]		= 0;
	obj->value[2]		= 0;
	obj->value[3]		= 0;
	obj->value[4]		= 0;
	obj->value[5]		= 0;
	for ( paf = obj->first_affect; paf; paf = paf_next )
	{
	    paf_next    = paf->next;
	    DISPOSE( paf );
	    top_affect--;
	}
	obj->first_affect	= NULL;
	obj->last_affect	= NULL;
	for ( ed = obj->first_extradesc; ed; ed = ed_next )
	{
	    ed_next		= ed->next;
	    if ( ed->description )
	      STRFREE( ed->description );
	    if ( ed->keyword )
	      STRFREE( ed->keyword );
	    DISPOSE( ed );
	    top_ed--;
	}
	obj->first_extradesc	= NULL;
	obj->last_extradesc	= NULL;
	for ( mprog = obj->mudprogs; mprog; mprog = mprog_next )
	{
	    mprog_next = mprog->next;
	    invalidate_mprog_editors( mprog );
	    if ( mprog->arglist )
	      STRFREE( mprog->arglist );
	    if ( mprog->comlist )
	      STRFREE( mprog->comlist );
	    DISPOSE( mprog );
	}
	obj->mudprogs		= NULL;
	obj->progtypes		= 0;
}

/*
 * clean out a mobile (index) (leave list pointers intact )	-Thoric
 */
void clean_mob( MOB_INDEX_DATA *mob )
{
	MPROG_DATA *mprog, *mprog_next;

	if ( !mob )
	  return;

	if ( mob->player_name )
	  STRFREE( mob->player_name );
	if ( mob->short_descr )
	  STRFREE( mob->short_descr );
	if ( mob->long_descr )
	  STRFREE( mob->long_descr  );
	if ( mob->description )
	  STRFREE( mob->description );
	mob->spec_fun	= NULL;
	mob->spec_2	= NULL;
	mob->pShop	= NULL;
	mob->progtypes	= 0;
	
	for ( mprog = mob->mudprogs; mprog; mprog = mprog_next )
	{
	    mprog_next = mprog->next;
	    invalidate_mprog_editors( mprog );
	    if ( mprog->arglist )
	      STRFREE( mprog->arglist );
	    if ( mprog->comlist )
	      STRFREE( mprog->comlist );
	    DISPOSE( mprog );
	}
	mob->mudprogs	 = NULL;
	mob->count	 = 0;	   mob->killed		= 0;
	mob->sex	 = 0;	   mob->level	        = 0;
	mob->act.reset();	   mob->affected_by.reset();
	mob->resistant.reset();    mob->immune.reset();
	mob->susceptible.reset();  mob->speaks.reset();
	mob->vip_flags.reset();
	mob->alignment	 = 0;
	mob->ac		 = 0;	   mob->hitnodice	= 0;
	mob->hitsizedice = 0;	   mob->hitplus		= 0;
	mob->damnodice	 = 0;	   mob->damsizedice	= 0;
	mob->damplus	 = 0;	   mob->gold		= 0;
	mob->exp	 = 0;	   mob->xflags.reset();
	mob->attacks.reset();	   mob->defenses.reset();
	mob->numattacks	 = 0;	   mob->speaking	= 0;
	mob->race	 = 0;	   mob->hitroll		= 0;
	mob->damroll	 = 0;
	mob->perm_str	 = 0;	   mob->perm_int	= 0;
	mob->perm_wis	 = 0;	   mob->perm_dex	= 0;
	mob->perm_con	 = 0;	   mob->perm_cha	= 0;
	mob->perm_lck	 = 0;	   mob->perm_frc	= 0;
	mob->saving_poison_death = 0;
	mob->saving_wand	 = 0;
	mob->saving_para_petri	 = 0;
	mob->saving_breath	 = 0;
	mob->saving_spell_staff	 = 0;
	mob->position	 = 0; 
	mob->defposition = 0;	   mob->height		= 0;
	mob->weight	 = 0;
}

extern int top_reset;

/*
 * Remove all resets from an area				-Thoric
 */
void clean_resets( AREA_DATA *tarea )
{
    RESET_DATA *pReset, *pReset_next;

    if ( !tarea )
        return;

    for ( pReset = tarea->first_reset; pReset; pReset = pReset_next )
    {
	pReset_next = pReset->next;
	DISPOSE( pReset );
	--top_reset;
    }
    tarea->first_reset	= NULL;
    tarea->last_reset	= NULL;
}

/*
 * "Fix" a character's stats					-Thoric
 */
void fix_char( CHAR_DATA *ch )
{
    AFFECT_DATA *aff;
    std::vector<OBJ_DATA *> carry;
    OBJ_DATA *obj;
    EquipmentSlots equipment;

    de_equip_char(ch, equipment);

    while ( (obj=ch->first_carrying) != NULL )
    {
	carry.push_back(obj);
	obj_from_char( obj );
    }

    for ( aff = ch->first_affect; aff; aff = aff->next )
	affect_modify( ch, aff, FALSE );

    ch->affected_by	= race_table[ch->race].affected;
    ch->mental_state	= 0;
    ch->hit		= UMAX( 1, ch->hit  );
    ch->mana		= UMAX( 1, ch->mana );
    ch->move		= UMAX( 1, ch->move );
    ch->armor		= 100;
    ch->mod_str		= 0;
    ch->mod_dex		= 0;
    ch->mod_wis		= 0;
    ch->mod_int		= 0;
    ch->mod_con		= 0;
    ch->mod_cha		= 0;
    ch->mod_lck		= 0;
    ch->damroll		= 0;
    ch->hitroll		= 0;
    ch->alignment	= URANGE( -1000, ch->alignment, 1000 );
    ch->saving_breath	= 0;
    ch->saving_wand	= 0;
    ch->saving_para_petri = 0;
    ch->saving_spell_staff = 0;
    ch->saving_poison_death = 0;

    ch->carry_weight	= 0;
    ch->carry_number	= 0;

    for ( aff = ch->first_affect; aff; aff = aff->next )
	affect_modify( ch, aff, TRUE );

    for (OBJ_DATA *carried : carry)
	obj_to_char(carried, ch, &equipment);

    re_equip_char(ch, equipment);
    gmcp_evt_char_vitals(ch);
    gmcp_evt_char_status(ch);
    gmcp_evt_char_stats(ch);
}


/*
 * Show an affect verbosely to a character			-Thoric
 */
void showaffect( CHAR_DATA *ch, AFFECT_DATA *paf )
{
	std::string buf;

	if ( !paf )
	{
	    bug( "showaffect: NULL paf" );
	    return;
	}
	if ( paf->location != APPLY_NONE && ( paf->modifier != 0 || paf->location == APPLY_AFFECT ) )
	{
	    switch( paf->location )
	    {
	      default:
		buf = str_printf("Affects %s by %d.\n",
		  affect_loc_name( paf->location ).c_str(), paf->modifier );
		break;
	      case APPLY_AFFECT:
		buf = str_printf("Affects %s by %s\n",
		  affect_loc_name( paf->location ).c_str(),
		  get_flag_name( aff_flags, paf->modifier, AFF_MAX ) );
		break;
	      case APPLY_WEAPONSPELL:
	      case APPLY_WEARSPELL:
	      case APPLY_REMOVESPELL:
		buf = str_printf("Casts spell '%s'\n",
			IS_VALID_SN(paf->modifier) ? resolve_game_context( ch->game )->skill_table[paf->modifier]->name
						   : "unknown" );
		break;
	      case APPLY_RESISTANT:
	      case APPLY_IMMUNE:
	      case APPLY_SUSCEPTIBLE:
		buf = str_printf("Affects %s by",
		  affect_loc_name( paf->location ).c_str() );
		  buf += " ";
		  buf += get_flag_name(ris_flags,paf->modifier, RIS_MAX);
		buf += "\n";
		break;
	    }
	    send_to_char( buf, ch );
	}
}

/*
 * Set the current global object to obj				-Thoric
 */
void set_cur_obj( OBJ_DATA *obj )
{
    cur_obj = obj->serial;
    cur_obj_extracted = FALSE;
    global_objcode = rNONE;
}

/*
 * Check the recently extracted object queue for obj		-Thoric
 */
bool obj_extracted( OBJ_DATA *obj )
{
    OBJ_DATA *cod;

    if ( !obj )
        return TRUE;
    
    if ( obj->serial == cur_obj
    &&   cur_obj_extracted )
	return TRUE;

    for (cod = resolve_game_context( obj->game )->extracted_obj_queue; cod; cod = cod->next )
	if ( obj == cod )
	     return TRUE;
    return FALSE;
}

/*
 * Stick obj onto extraction queue
 */
void queue_extracted_obj( OBJ_DATA *obj )
{
    GameContext *game = resolve_game_context( obj->game );
    ++cur_qobjs;
    obj->next = game->extracted_obj_queue;
    game->extracted_obj_queue = obj;
}

/* Deallocates the memory used by a single object after it's been extracted. FUSS/DV 3-13-26*/
void free_obj( OBJ_DATA * obj )
{
   AFFECT_DATA *paf, *paf_next;
   EXTRA_DESCR_DATA *ed, *ed_next;
// REL_DATA *RQueue, *rq_next;
   MPROG_ACT_LIST *mpact, *mpact_next;

   for( mpact = obj->mpact; mpact; mpact = mpact_next )
   {
      mpact_next = mpact->next;
      if ( mpact->buf )
         STR_DISPOSE( mpact->buf );
      DISPOSE( mpact );
   }

   /*
    * remove affects 
    */
   for( paf = obj->first_affect; paf; paf = paf_next )
   {
      paf_next = paf->next;
      DISPOSE( paf );
   }
   obj->first_affect = obj->last_affect = NULL;

   /*
    * remove extra descriptions 
    */
   for( ed = obj->first_extradesc; ed; ed = ed_next )
   {
      ed_next = ed->next;
      if ( ed->description )
         STRFREE( ed->description );
      if ( ed->keyword )
         STRFREE( ed->keyword );
      DISPOSE( ed );
      --top_ed;
   }
   obj->first_extradesc = obj->last_extradesc = NULL;
/* Some stuff from FUSS that ain't in SWRIP - DV 3-13-26
   for( RQueue = first_relation; RQueue; RQueue = rq_next )
   {
      rq_next = RQueue->next;
      if( RQueue->Type == relOSET_ON )
      {
         if( obj == RQueue->Subject )
            ( ( CHAR_DATA * ) RQueue->Actor )->dest_buf = NULL;
         else
            continue;
         UNLINK( RQueue, first_relation, last_relation, next, prev );
         DISPOSE( RQueue );
      }
   } */
   if ( obj->name )
      STRFREE( obj->name );
   if ( obj->description )
      STRFREE( obj->description );
   if ( obj->short_descr )
      STRFREE( obj->short_descr );
   if ( obj->action_desc )
      STRFREE( obj->action_desc );
   if ( obj->armed_by )
      STRFREE( obj->armed_by );
   DISPOSE( obj );
   return;
}

/*
 * Clean out the extracted object queue
 */
void clean_obj_queue( GameContext *game)
{
    OBJ_DATA *obj;
    GameContext *ctx = resolve_game_context( game );

    while ( ctx->extracted_obj_queue )
    {
    	obj = ctx->extracted_obj_queue;
    	ctx->extracted_obj_queue = ctx->extracted_obj_queue->next;
/*    	STRFREE( obj->name        );
    	STRFREE( obj->description );
	    STRFREE( obj->short_descr );
	    DISPOSE( obj );
*/      free_obj( obj );
	    --cur_qobjs;
    }
}

/*
 * Set the current global character to ch			-Thoric
 */
void set_cur_char( CHAR_DATA *ch )
{
    cur_char	   = ch;
    cur_char_died  = FALSE;
    cur_room	   = ch->in_room;
    global_retcode = rNONE;
}

/*
 * Check to see if ch died recently				-Thoric
 */
bool char_died( CHAR_DATA *ch )
{
    EXTRACT_CHAR_DATA *ccd;

    if ( ch == cur_char && cur_char_died )
	return TRUE;

    for (ccd = resolve_game_context( ch ? ch->game : nullptr )->extracted_char_queue; ccd; ccd = ccd->next )
	if ( ccd->ch == ch && ccd->extract )
	     return TRUE;
    return FALSE;
}

/*
 * Add ch to the queue of recently extracted characters		-Thoric
 */
void queue_extracted_char( CHAR_DATA *ch, bool extract )
{
    EXTRACT_CHAR_DATA *ccd;

    if ( !ch )
    {
	bug( "queue_extracted char: ch = NULL" );
	return;
    }
    GameContext *game = resolve_game_context( ch->game );
    CREATE( ccd, EXTRACT_CHAR_DATA, 1 );
    ccd->ch			= ch;
    ccd->room			= ch->in_room;
    ccd->extract		= extract;
    if ( ch == cur_char )
      ccd->retcode		= global_retcode;
    else
      ccd->retcode		= rCHAR_DIED;
    ccd->next			= game->extracted_char_queue;
    game->extracted_char_queue	= ccd;
    cur_qchars++;
}

/*
 * clean out the extracted character queue
 */
void clean_char_queue( GameContext *game)
{
    EXTRACT_CHAR_DATA *ccd;
    GameContext *ctx = resolve_game_context( game );

    for ( ccd = ctx->extracted_char_queue; ccd; ccd = ctx->extracted_char_queue )
    {
	ctx->extracted_char_queue = ccd->next;
	if ( ccd->extract )
	  free_char( ccd->ch );
	DISPOSE( ccd );
	--cur_qchars;
    }
}

/*
 * Add a timer to ch						-Thoric
 * Support for "call back" time delayed commands
 */
void add_timer( CHAR_DATA *ch, sh_int type, sh_int count, DO_FUN *fun, int value )
{
    TIMER *timer;

    for ( timer = ch->first_timer; timer; timer = timer->next )
	if ( timer->type == type )
	{
	   timer->count  = count;
	   timer->do_fun = fun;
	   timer->value	 = value;
	   break;
	}	
    if ( !timer )
    {
	CREATE( timer, TIMER, 1 );
	timer->count	= count;
	timer->type	= type;
	timer->do_fun	= fun;
	timer->value	= value;
	LINK( timer, ch->first_timer, ch->last_timer, next, prev );
    }
}

TIMER *get_timerptr( CHAR_DATA *ch, sh_int type )
{
    TIMER *timer;

    for ( timer = ch->first_timer; timer; timer = timer->next )
      if ( timer->type == type )
        return timer;
    return NULL;
}

sh_int get_timer( CHAR_DATA *ch, sh_int type )
{
    TIMER *timer;

    if ( (timer = get_timerptr( ch, type )) != NULL )
      return timer->count;
    else
      return 0;
}

void extract_timer( CHAR_DATA *ch, TIMER *timer )
{
    if ( !timer )
    {
	bug( "extract_timer: NULL timer" );
	return;
    }

    UNLINK( timer, ch->first_timer, ch->last_timer, next, prev );
    DISPOSE( timer );
    return;
}

void remove_timer( CHAR_DATA *ch, sh_int type )
{
    TIMER *timer;

    for ( timer = ch->first_timer; timer; timer = timer->next )
       if ( timer->type == type )
         break;

    if ( timer )
      extract_timer( ch, timer );
}

bool in_soft_range( CHAR_DATA *ch, AREA_DATA *tarea )
{
  if ( !tarea )
    return TRUE;
  if ( IS_IMMORTAL(ch) )
    return TRUE;
  else
  if ( IS_NPC(ch) )
    return TRUE;
  else
  if ( ch->top_level >= tarea->low_soft_range && ch->top_level <= tarea->hi_soft_range )
    return TRUE;
  else
    return FALSE;
}

bool in_hard_range( CHAR_DATA *ch, AREA_DATA *tarea )
{
  if ( !tarea )
    return TRUE;
  if ( IS_IMMORTAL(ch) )
    return TRUE;
  else
  if ( IS_NPC(ch) )
    return TRUE;
  else
  if ( ch->top_level >= tarea->low_hard_range && ch->top_level <= tarea->hi_hard_range )
    return TRUE;
  else
    return FALSE;
}


/*
 * Scryn, standard luck check 2/2/96
 */
bool chance( CHAR_DATA *ch, sh_int percent ) 
{
/*  sh_int clan_factor, ms;*/
    sh_int deity_factor, ms;

    if (!ch)
    {
	bug("Chance: null ch!");
	return FALSE;
    }

/* Code for clan stuff put in by Narn, Feb/96.  The idea is to punish clan
members who don't keep their alignment in tune with that of their clan by
making it harder for them to succeed at pretty much everything.  Clan_factor
will vary from 1 to 3, with 1 meaning there is no effect on the player's
change of success, and with 3 meaning they have half the chance of doing
whatever they're trying to do. 

Note that since the neutral clannies can only be off by 1000 points, their
maximum penalty will only be half that of the other clan types.

  if ( IS_CLANNED( ch ) )
    clan_factor = 1 + abs( ch->alignment - ch->pcdata->clan->alignment ) / 1000; 
  else
    clan_factor = 1;
*/
/* Mental state bonus/penalty:  Your mental state is a ranged value with
 * zero (0) being at a perfect mental state (bonus of 10).
 * negative values would reflect how sedated one is, and
 * positive values would reflect how stimulated one is.
 * In most circumstances you'd do best at a perfectly balanced state.
 */
  
    deity_factor = 0;

  ms = 10 - abs(ch->mental_state);

  if ( (number_percent() - get_curr_lck(ch) + 13 - ms) + deity_factor <= 
percent )
    return TRUE;
  else
    return FALSE;
}

bool chance_attrib( CHAR_DATA *ch, sh_int percent, sh_int attrib )
{
/* Scryn, standard luck check + consideration of 1 attrib 2/2/96*/ 
  sh_int  deity_factor;

  if (!ch)
  {
    bug("Chance: null ch!");
    return FALSE;
  }

    deity_factor = 0;

  if (number_percent() - get_curr_lck(ch) + 13 - attrib + 13 + deity_factor <= percent )
    return TRUE;
  else
    return FALSE;

}


/*
 * Make a simple clone of an object (no extras...yet)		-Thoric
 */
OBJ_DATA *clone_object( OBJ_DATA *obj )
{
    OBJ_DATA *clone;

    CREATE( clone, OBJ_DATA, 1 );
    clone->game = obj->game;
    clone->pIndexData	= obj->pIndexData;
    clone->name		= QUICKLINK( obj->name );
    clone->short_descr	= QUICKLINK( obj->short_descr );
    clone->description	= QUICKLINK( obj->description );
    clone->action_desc	= QUICKLINK( obj->action_desc );
    clone->item_type	= obj->item_type;
    clone->objflags	    = obj->objflags;
    clone->trig_flags   = obj->trig_flags;
    clone->blaster_setting = obj->blaster_setting;
    clone->armed_by     = obj->armed_by ? QUICKLINK(obj->armed_by) : NULL;
    clone->wear_flags	= obj->wear_flags;
    clone->wear_loc	= obj->wear_loc;
    clone->weight	= obj->weight;
    clone->cost		= obj->cost;
    clone->level	= obj->level;
    clone->timer	= obj->timer;
    clone->value[0]	= obj->value[0];
    clone->value[1]	= obj->value[1];
    clone->value[2]	= obj->value[2];
    clone->value[3]	= obj->value[3];
    clone->value[4]	= obj->value[4];
    clone->value[5]	= obj->value[5];
    clone->count	= 1;
    ++obj->pIndexData->count;
    ++numobjsloaded;
    ++physicalobjects;
    cur_obj_serial = UMAX((cur_obj_serial + 1 ) & (BV30-1), 1);
    clone->serial = clone->pIndexData->serial = cur_obj_serial;
    GameContext *game = resolve_game_context( clone->game );
    LINK( clone, game->first_object, game->last_object, next, prev );
    return clone;
}

/*
 * If possible group obj2 into obj1				-Thoric
 * This code, along with clone_object, obj->count, and special support
 * for it implemented throughout handler.c and save.c should show improved
 * performance on MUDs with players that hoard tons of potions and scrolls
 * as this will allow them to be grouped together both in memory, and in
 * the player files.
 */
OBJ_DATA *group_object( OBJ_DATA *obj1, OBJ_DATA *obj2 )
{
    if ( !obj1 || !obj2 )
	return NULL;
    if ( obj1 == obj2 )
	return obj1;

    if ( obj1->pIndexData == obj2->pIndexData
/*
    &&	!obj1->pIndexData->mudprogs
    &&  !obj2->pIndexData->mudprogs
*/
    && !str_cmp( obj1->name, obj2->name )
    && !str_cmp( obj1->short_descr, obj2->short_descr )
    && !str_cmp( obj1->description, obj2->description )
    && !str_cmp( obj1->action_desc, obj2->action_desc )
    &&   obj1->item_type	== obj2->item_type
    &&   obj1->objflags	    == obj2->objflags
    &&   obj1->trig_flags   == obj2->trig_flags
    &&   obj1->blaster_setting == obj2->blaster_setting
    &&  !str_cmp( obj1->armed_by ? obj1->armed_by : "", obj2->armed_by ? obj2->armed_by : "" )
    &&   obj1->wear_flags	== obj2->wear_flags
    &&   obj1->wear_loc		== obj2->wear_loc
    &&	 obj1->weight		== obj2->weight
    &&	 obj1->cost		== obj2->cost
    &&   obj1->level		== obj2->level
    &&   obj1->timer		== obj2->timer
    &&	 obj1->value[0]		== obj2->value[0]
    &&	 obj1->value[1]		== obj2->value[1]
    &&	 obj1->value[2]		== obj2->value[2]
    &&	 obj1->value[3]		== obj2->value[3]
    &&	 obj1->value[4]		== obj2->value[4]
    &&	 obj1->value[5]		== obj2->value[5]
    &&   obj1->count > 0 && obj2->count > 0
    &&   obj1->count <= std::numeric_limits<sh_int>::max() - obj2->count
    &&	!obj1->first_extradesc  && !obj2->first_extradesc
    &&  !obj1->first_affect	&& !obj2->first_affect
    &&  !obj1->first_content	&& !obj2->first_content )
    {
	obj1->count += obj2->count;
	obj1->pIndexData->count += obj2->count;	/* to be decremented in */
	numobjsloaded += obj2->count;		/* extract_obj */
	extract_obj( obj2 );
	return obj1;
    }
    return obj2;
}

/*
 * Split off a grouped object					-Thoric
 * decreased obj's count to num, and creates a new object containing the rest
 */
void split_obj( OBJ_DATA *obj, int num )
{
    int count;
    OBJ_DATA *rest;

    if (!obj)
        return;

    count =obj->count;
    
    if ( count <= num || num <= 0 )
      return;

    rest = clone_object(obj);
    for ( const AFFECT_DATA *source = obj->first_affect; source; source = source->next )
    {
	AFFECT_DATA *copy;
	CREATE( copy, AFFECT_DATA, 1 );
	*copy = *source;
	LINK( copy, rest->first_affect, rest->last_affect, next, prev );
    }
    for ( const EXTRA_DESCR_DATA *source = obj->first_extradesc; source; source = source->next )
    {
	EXTRA_DESCR_DATA *copy;
	CREATE( copy, EXTRA_DESCR_DATA, 1 );
	copy->keyword = QUICKLINK(source->keyword);
	copy->description = QUICKLINK(source->description);
	LINK( copy, rest->first_extradesc, rest->last_extradesc, next, prev );
	++top_ed;
    }
    --obj->pIndexData->count;	/* since clone_object() ups this value */
    --numobjsloaded;
    rest->count = obj->count - num;
    obj->count = num;

    if ( obj->carried_by )
    {
	rest->wear_loc = WEAR_NONE;
	LINK( rest, obj->carried_by->first_carrying,
		   obj->carried_by->last_carrying,
		   next_content, prev_content );
	rest->carried_by	 	= obj->carried_by;
	rest->in_room	 		= NULL;
	rest->in_obj	 		= NULL;
    }
    else
    if ( obj->in_room )
    {
	LINK( rest, obj->in_room->first_content, obj->in_room->last_content,
		    next_content, prev_content );
	rest->carried_by	 	= NULL;
	rest->in_room	 		= obj->in_room;
	rest->in_obj	 		= NULL;
    }
    else
    if ( obj->in_obj )
    {
	if ( obj->next_content )
	    INSERT( rest, obj->next_content, obj->in_obj->first_content, next_content, prev_content );
	else
	    LINK( rest, obj->in_obj->first_content, obj->in_obj->last_content, next_content, prev_content );
	rest->in_obj			 = obj->in_obj;
	rest->in_room			 = NULL;
	rest->carried_by		 = NULL;
    }
}

void separate_obj( OBJ_DATA *obj )
{
    split_obj( obj, 1 );
}

/*
 * Empty an obj's contents... optionally into another obj, or a room
 */
bool empty_obj( OBJ_DATA *obj, OBJ_DATA *destobj, ROOM_INDEX_DATA *destroom )
{
    OBJ_DATA *otmp, *otmp_next;
    bool movedsome = FALSE;

    if ( !obj )
    {
	bug( "empty_obj: NULL obj" );
	return FALSE;
    }
    CHAR_DATA *ch = obj->carried_by;
    if ( destobj || (!destroom && !ch && (destobj = obj->in_obj) != NULL) )
    {
	for ( OBJ_DATA *ancestor = destobj; ancestor; ancestor = ancestor->in_obj )
	    if ( ancestor == obj )
		return FALSE;
	for ( otmp = obj->first_content; otmp; otmp = otmp_next )
	{
	    otmp_next = otmp->next_content;
	    /* Container capacity includes the shell, as it does for put. */
	    if ( destobj->item_type == ITEM_CONTAINER
	    &&   static_cast<long long>(get_obj_weight(otmp)) + get_obj_weight(destobj)
		 > destobj->value[0] )
		continue;
	    obj_from_obj( otmp );
	    obj_to_obj( otmp, destobj );
	    movedsome = TRUE;
	}
	return movedsome;
    }
    if ( destroom || (!ch && (destroom = obj->in_room) != NULL) )
    {
	for ( otmp = obj->first_content; otmp; otmp = otmp_next )
	{
	    if ( ch && (otmp->pIndexData->progtypes & DROP_PROG) && otmp->count > 1 )
		separate_obj( otmp );
	    otmp_next = otmp->next_content;
	    obj_from_obj( otmp );
	    otmp = obj_to_room( otmp, destroom );
	    movedsome = TRUE;
	    if ( ch && !obj_extracted(otmp) )
	    {
		oprog_drop_trigger( ch, otmp );		/* mudprogs */
		if ( obj_extracted(obj) )
		    break;
		if ( char_died(ch) )
		  ch = NULL;
		if ( otmp_next && (obj_extracted(otmp_next) || otmp_next->in_obj != obj) )
		    otmp_next = obj->first_content;
	    }
	}
	return movedsome;
    }
    if ( ch )
    {
	for ( otmp = obj->first_content; otmp; otmp = otmp_next )
	{
	    otmp_next = otmp->next_content;
	    obj_from_obj( otmp );
	    obj_to_char( otmp, ch );
	    movedsome = TRUE;
	}
	return movedsome;
    }
    bug( "empty_obj: could not determine a destination for vnum %d",
	obj->pIndexData->vnum );
    return FALSE;
}

/*
 * Improve mental state						-Thoric
 */
void better_mental_state( CHAR_DATA *ch, int mod )
{
    int c = URANGE( 0, abs(mod), 20 );
    int con = get_curr_con(ch);

    c += number_percent() < con ? 1 : 0;

    if ( ch->mental_state < 0 )
	ch->mental_state = URANGE( -100, ch->mental_state + c, 0 );
    else
    if ( ch->mental_state > 0 )
	ch->mental_state = URANGE( 0, ch->mental_state - c, 100 );
}

/*
 * Deteriorate mental state					-Thoric
 */
void worsen_mental_state( CHAR_DATA *ch, int mod )
{
    int c   = URANGE( 0, abs(mod), 20 );
    int con = get_curr_con(ch);


    c -= number_percent() < con ? 1 : 0;
    if ( c < 1 )
	return;

    if ( is_droid(ch) )
        return;

    if ( ch->mental_state < 0 )
	ch->mental_state = URANGE( -100, ch->mental_state - c, 100 );
    else
    if ( ch->mental_state > 0 )
	ch->mental_state = URANGE( -100, ch->mental_state + c, 100 );
    else
	ch->mental_state -= c;
}


static constexpr long long economy_unit = 1000000000LL;
static constexpr long long economy_max =
    (static_cast<long long>(std::numeric_limits<int>::max()) + 1) * economy_unit - 1;

static long long area_economy( const AREA_DATA *area )
{
    return std::clamp(area->high_economy * economy_unit + area->low_economy, 0LL, economy_max);
}

static void change_area_economy( AREA_DATA *area, long long gold )
{
    if ( !area )
	return;
    const long long balance = std::clamp(area_economy(area) + gold, 0LL, economy_max);
    area->high_economy = balance / economy_unit;
    area->low_economy = balance % economy_unit;
}

void boost_economy( AREA_DATA *tarea, int gold )
{
    change_area_economy(tarea, gold);
}

void lower_economy( AREA_DATA *tarea, int gold )
{
    change_area_economy(tarea, -static_cast<long long>(gold));
}

/*
 * Check to see if economy has at least this much gold		   -Thoric
 */
bool economy_has( AREA_DATA *tarea, int gold )
{
    return tarea && area_economy(tarea) >= gold;
}

/*
 * Used in db.c when resetting a mob into an area		    -Thoric
 * Makes sure mob doesn't get more than 10% of that area's gold,
 * and reduces area economy by the amount of gold given to the mob
 */
void economize_mobgold( CHAR_DATA *mob )
{
    if ( !mob )
	return;
    const long long level_limit = 400LL * mob->top_level * mob->top_level;
    mob->gold = std::clamp<long long>(mob->gold, 0, level_limit);
    if ( !mob->in_room || !mob->in_room->area )
	return;
    AREA_DATA *tarea = mob->in_room->area;

    mob->gold = std::min<long long>(mob->gold, area_economy(tarea) / 10);
    if ( mob->gold )
	lower_economy( tarea, mob->gold );
}


/*
 * Add another notch on that there belt... ;)
 * Keep track of the last so many kills by vnum			-Thoric
 */
void add_kill( CHAR_DATA *ch, CHAR_DATA *mob )
{
    int x, vnum;
    sh_int track;

    if ( IS_NPC(ch) )
	return;

    if ( !IS_NPC(mob) )
	return;

    vnum = mob->pIndexData->vnum;
    track = URANGE( 2, ((ch->skill_level[COMBAT_ABILITY]+3) * MAX_KILLTRACK)/LEVEL_AVATAR, MAX_KILLTRACK );
    for ( x = 0; x < track; x++ )
	if ( ch->pcdata->killed[x].vnum == vnum )
	{
	    if ( ch->pcdata->killed[x].count < 50 )
		++ch->pcdata->killed[x].count;
	    return;
	}
	else
	if ( ch->pcdata->killed[x].vnum == 0 )
	    break;
    memmove( (char *) ch->pcdata->killed+sizeof(KILLED_DATA),
		ch->pcdata->killed, (track-1) * sizeof(KILLED_DATA) );
    ch->pcdata->killed[0].vnum  = vnum;
    ch->pcdata->killed[0].count = 1;
    if ( track < MAX_KILLTRACK )
	ch->pcdata->killed[track].vnum = 0;
}

/*
 * Return how many times this player has killed this mob	-Thoric
 * Only keeps track of so many (MAX_KILLTRACK), and keeps track by vnum
 */
int times_killed( CHAR_DATA *ch, CHAR_DATA *mob )
{
    int x, vnum;
    sh_int track;

    if ( IS_NPC(ch) )
	return 0;

    if ( !IS_NPC(mob) )
	return 0;

    vnum = mob->pIndexData->vnum;
    track = URANGE( 2, ((ch->skill_level[COMBAT_ABILITY]+3) * MAX_KILLTRACK)/LEVEL_AVATAR, MAX_KILLTRACK );
    for ( x = 0; x < track; x++ )
	if ( ch->pcdata->killed[x].vnum == vnum )
	    return ch->pcdata->killed[x].count;
	else
	if ( ch->pcdata->killed[x].vnum == 0 )
	    break;
    return 0;
}

void check_switches( bool possess ) // switches from Valcados/Samson/FUSS - DV Added 3-13-26
{
   CHAR_DATA *ch;

   for( ch = GameContext::current()->first_char; ch; ch = ch->next )
      check_switch( ch, possess );
}

void check_switch( CHAR_DATA *ch, bool possess )
{
   AFFECT_DATA *paf;
   CMDTYPE *cmd;
   int hash, trust = get_trust(ch);
   GameContext *game = resolve_game_context( ch->game );

   if( !ch->switched )
      return;

   if( !possess )
   {
      for( paf = ch->switched->first_affect; paf; paf = paf->next )
      {
         if( paf->duration == -1 )
            continue;
         if( paf->type != -1 && game->skill_table[paf->type]->spell_fun == spell_possess )
            return;
      }
   }

   for( hash = 0; hash < 126; hash++ )
   {
      for( cmd = game->command_hash[hash]; cmd; cmd = cmd->next )
      {
         if( cmd->do_fun != do_switch )
            continue;
         if( cmd->level <= trust )
            return;

         if( !IS_NPC(ch) && ch->pcdata->bestowments && is_name( cmd->name, ch->pcdata->bestowments )
          && cmd->level <= trust )
            return;
      }
   }

   if( !possess )
   {
      set_char_color( AT_BLUE, ch->switched );
      send_to_char( "You suddenly forfeit the power to switch!\n", ch->switched );
   }
   do_return( ch->switched, "" );
}
