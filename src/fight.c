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
*			    Battle & death module			   *
****************************************************************************/

#include <sys/types.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include "mud.h"

extern char		lastplayercmd[MAX_INPUT_LENGTH];
extern CHAR_DATA *	gch_prev;

/* From Skills.c */
int ris_save( CHAR_DATA *ch, int chance, int ris );

/*
 * Local functions.
 */
void	dam_message	args( ( CHAR_DATA *ch, CHAR_DATA *victim, int dam,
			    int dt ) );
void	death_cry	args( ( CHAR_DATA *ch ) );
void	group_gain	args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
int	xp_compute	args( ( CHAR_DATA *gch, CHAR_DATA *victim ) );
int	align_compute	args( ( CHAR_DATA *gch, CHAR_DATA *victim ) );
ch_ret	one_hit		args( ( CHAR_DATA *ch, CHAR_DATA *victim, int dt ) );
static void raw_kill( CHAR_DATA *ch, CHAR_DATA *victim, bool recycle_gold );
int	obj_hitroll	args( ( OBJ_DATA *obj ) );
bool    get_cover( CHAR_DATA *ch );
bool	dual_flip = FALSE;

//Find the first weapon flag - hopefully on an object
size_t get_first_weapon_flag(const FLAG_SET &bv)
{
    for (size_t bit = WEAPON_FIRST; bit < WEAPON_MAX; ++bit)
    {
        if (bv.test(bit))
            return bit;
    }

    return (size_t)-1;
}

/*
 * Check to see if weapon is poisoned.
 */
bool is_wielding_poisoned( CHAR_DATA *ch )
{
         OBJ_DATA *obj;

         if ( ( obj = get_eq_char( ch, WEAR_WIELD ) 	)
         &&   (BV_IS_SET( obj->objflags, ITEM_POISONED) )	)
                  return TRUE;

         return FALSE;

}

/*
 * hunting, hating and fearing code				-Thoric
 */
bool is_hunting( CHAR_DATA *ch, CHAR_DATA *victim )
{
    if ( !ch->hunting || ch->hunting->who != victim )
      return FALSE;
    
    return TRUE;    
}

bool is_hating( CHAR_DATA *ch, CHAR_DATA *victim )
{
    if ( !ch->hating || ch->hating->who != victim )
      return FALSE;
    
    return TRUE;    
}

bool is_fearing( CHAR_DATA *ch, CHAR_DATA *victim )
{
    if ( !ch->fearing || ch->fearing->who != victim )
      return FALSE;
    
    return TRUE;    
}

void stop_hunting( CHAR_DATA *ch )
{
    if ( ch->hunting )
    {
	STRFREE( ch->hunting->name );
	DISPOSE( ch->hunting );
	ch->hunting = NULL;
    }
    return;
}

void stop_hating( CHAR_DATA *ch )
{
    if ( ch->hating )
    {
	STRFREE( ch->hating->name );
	DISPOSE( ch->hating );
	ch->hating = NULL;
    }
    return;
}

void stop_fearing( CHAR_DATA *ch )
{
    if ( ch->fearing )
    {
	STRFREE( ch->fearing->name );
	DISPOSE( ch->fearing );
	ch->fearing = NULL;
    }
    return;
}

void start_hunting( CHAR_DATA *ch, CHAR_DATA *victim )
{
    if ( ch->hunting )
      stop_hunting( ch );

    CREATE( ch->hunting, HHF_DATA, 1 );
    ch->hunting->name = QUICKLINK( victim->name );
    ch->hunting->who  = victim;
    return;
}

void start_hating( CHAR_DATA *ch, CHAR_DATA *victim )
{
    if ( ch->hating )
      stop_hating( ch );

    CREATE( ch->hating, HHF_DATA, 1 );
    ch->hating->name = QUICKLINK( victim->name );
    ch->hating->who  = victim;
    return;
}

void start_fearing( CHAR_DATA *ch, CHAR_DATA *victim )
{
    if ( ch->fearing )
      stop_fearing( ch );

    CREATE( ch->fearing, HHF_DATA, 1 );
    ch->fearing->name = QUICKLINK( victim->name );
    ch->fearing->who  = victim;
    return;
}


int max_fight( CHAR_DATA *ch )
{
    return 8;
}

/*
 * Control the fights going on.
 * Called periodically by update_handler.
 * Many hours spent fixing bugs in here by Thoric, as noted by residual
 * debugging checks.  If you never get any of these error messages again
 * in your logs... then you can comment out some of the checks without
 * worry.
 */
void violence_update( GameContext *game )
{
    std::string buf;
    CHAR_DATA *ch;
    CHAR_DATA *lst_ch;
    CHAR_DATA *victim;
    CHAR_DATA *rch, *rch_next;
    AFFECT_DATA *paf, *paf_next;
    TIMER	*timer, *timer_next;
    ch_ret     retcode;
    SKILLTYPE	*skill;

    lst_ch = NULL;
    for ( ch = last_char; ch; lst_ch = ch, ch = gch_prev )
    {
        if (!ch->game)
            ch->game = game;
        set_cur_char( ch );

        if ( ch == first_char && ch->prev )
        {
            bug( "ERROR: first_char->prev != NULL, fixing..." );
            ch->prev = NULL;
        }

        gch_prev	= ch->prev;

        if ( gch_prev && gch_prev->next != ch )
        {
            bug( "FATAL: violence_update: %s->prev->next doesn't point to ch.", ch->name ? ch->name : "(null)" );
            bug( "Short-cutting here" );
            ch->prev = NULL;
            gch_prev = NULL;
            if ( !char_died(ch) && ch->in_room && ch->name )
                do_shout( ch, "Thoric says, 'Prepare for the worst!'" );
        }

        /*
        * See if we got a pointer to someone who recently died...
        * if so, either the pointer is bad... or it's a player who
        * "died", and is back at the healer...
        * Since he/she's in the char_list, it's likely to be the later...
        * and should not already be in another fight already
        */
        if ( char_died(ch) )
            continue;

        /*
        * See if we got a pointer to some bad looking data...
        */
        if ( !ch->in_room || !ch->name )
        {
            log_string( "violence_update: bad ch record!  (Shortcutting.)" );
            log_printf( "ch: %p  ch->in_room: %p  ch->prev: %p  ch->next: %p",
                ch, ch->in_room, ch->prev, ch->next );
            log_string( lastplayercmd );
            if ( lst_ch )
            log_printf( "lst_ch: %p  lst_ch->prev: %p  lst_ch->next: %p",
                    lst_ch, lst_ch->prev, lst_ch->next );
            else
            log_printf( "lst_ch: NULL" );
            gch_prev = NULL;
            continue;
        }

            /*
            * Experience gained during battle deceases as battle drags on
            */
        if ( ch->fighting )
        if ( (++ch->fighting->duration % 24) == 0 )
            ch->fighting->xp = ((ch->fighting->xp * 9) / 10);


        for ( timer = ch->first_timer; timer; timer = timer_next )
        {
            timer_next = timer->next;
            if ( --timer->count <= 0 )
            {
                if ( timer->type == TIMER_DO_FUN && timer->do_fun )
                {
                    int tempsub;

                    tempsub = ch->substate;
                    ch->substate = timer->value;
                    (timer->do_fun)( ch, "" );
                    if ( char_died(ch) )
                        break;
                    ch->substate = tempsub;
                }
                {
                    bool timer_present = false;
                    bool next_present = ( timer_next == NULL );
                    for ( TIMER *tchk = ch->first_timer; tchk; tchk = tchk->next )
                    {
                        if ( tchk == timer && tchk->count <= 0 )
                            timer_present = true;
                        if ( tchk == timer_next )
                            next_present = true;
                    }
                    if ( timer_present )
                        extract_timer( ch, timer );
                    if ( !next_present )
                        break;
                }
            }
        }

        if ( char_died(ch) )
        continue;

        /*
        * We need spells that have shorter durations than an hour.
        * So a melee round sounds good to me... -Thoric
        */
        for ( paf = ch->first_affect; paf; paf = paf_next )
        {
            paf_next	= paf->next;
            if ( paf->duration > 0 )
            paf->duration--;
            else
            if ( paf->duration < 0 )
            ;
            else
            {
            if ( !paf_next
            ||    paf_next->type != paf->type
            ||    paf_next->duration > 0 )
            {
                skill = get_skilltype(paf->type);
                if ( paf->type > 0 && skill && skill->msg_off )
                {
                            set_char_color( AT_WEAROFF, ch );
                send_to_char( skill->msg_off, ch );
                send_to_char( "\n", ch );
                }
            }
            if ( paf->type == gsn_possess && ch->desc && ch->desc->original )
                {
                    ch->desc->character       = ch->desc->original;
                    ch->desc->original        = NULL;
                    ch->desc->character->desc = ch->desc;
                    ch->desc->character->switched = NULL;
                    ch->desc                  = NULL;
            }
            affect_remove( ch, paf );
            }
        }
        
        if ( ( victim = who_fighting( ch ) ) == NULL
        ||   IS_AFFECTED( ch, AFF_PARALYSIS ) )
            continue;

        retcode = rNONE;

        if ( BV_IS_SET(ch->in_room->room_flags, ROOM_SAFE ) )
        {
            log_printf( "violence_update: %s fighting %s in a SAFE room.",
                ch->name, victim->name );
            stop_fighting( ch, TRUE );
        }
        else
        if ( IS_AWAKE(ch) && ch->in_room == victim->in_room )
            retcode = multi_hit( ch, victim, TYPE_UNDEFINED );
        else
            stop_fighting( ch, FALSE );

        if ( char_died(ch) )
            continue;

        if ( retcode == rCHAR_DIED
        || ( victim = who_fighting( ch ) ) == NULL )
            continue;

        if( IS_NPC(ch) )
        {
            do_wear( ch, "blaster" );
            if ( char_died(ch) || !ch->in_room )
                continue;
            do_wear( ch, "all" );
            if ( char_died(ch) || !ch->in_room )
                continue;
        }

        if ( ( victim = who_fighting( ch ) ) == NULL || char_died( victim ) )
            continue;

        /*
        *  Mob triggers
        */
        rprog_rfight_trigger( ch );
        if ( char_died(ch) || !ch->in_room || ( victim = who_fighting( ch ) ) == NULL || char_died( victim ) )
            continue;
        mprog_hitprcnt_trigger( ch, victim );
        if ( char_died(ch) || !ch->in_room || ( victim = who_fighting( ch ) ) == NULL || char_died( victim ) )
            continue;
        mprog_fight_trigger( ch, victim );
        if ( char_died(ch) || !ch->in_room || ( victim = who_fighting( ch ) ) == NULL || char_died( victim ) )
            continue;

        /*
        * Fun for the whole family!
        */
        {
            ROOM_INDEX_DATA *fight_room = ch->in_room;
            for ( rch = fight_room->first_person; rch; rch = rch_next )
            {
                rch_next = rch->next_in_room;

                if ( char_died(ch) || ch->in_room != fight_room || char_died(victim) || who_fighting(ch) != victim )
                    break;

                if ( IS_AWAKE(rch) && !rch->fighting )
                {
                /*
                * PC's auto-assist others in their group.
                */
                if ( !IS_NPC(ch) || IS_AFFECTED(ch, AFF_CHARM) )
                {
                    if ( ( !IS_NPC(rch) || IS_AFFECTED(rch, AFF_CHARM) )
                    &&   is_same_group(ch, rch) )
                    multi_hit( rch, victim, TYPE_UNDEFINED );
                    if ( rch_next && ( char_died(rch_next) || rch_next->in_room != fight_room ) )
                        break;
                    continue;
                }

                /*
                * NPC's assist NPC's of same type or 12.5% chance regardless.
                */
                if ( IS_NPC(rch) && !IS_AFFECTED(rch, AFF_CHARM)
                &&  !BV_IS_SET(rch->act, ACT_NOASSIST) )
                {
                    if ( char_died(ch) )
                    break;
                    if ( rch->pIndexData == ch->pIndexData
                    ||   number_bits( 3 ) == 0 )
                    {
                    CHAR_DATA *vch;
                    CHAR_DATA *target;
                    int number;

                    target = NULL;
                    number = 0;
                    for ( vch = fight_room->first_person; vch; vch = vch->next_in_room )
                    {
                        if ( can_see( rch, vch )
                        &&   is_same_group( vch, victim )
                        &&   number_range( 0, number ) == 0 )
                        {
                        target = vch;
                        number++;
                        }
                    }

                    if ( target )
                        multi_hit( rch, target, TYPE_UNDEFINED );
                    if ( rch_next && ( char_died(rch_next) || rch_next->in_room != fight_room ) )
                        break;
                    }
                }
                }
            }
        }
    }

    return;
}



/*
 * Do one group of attacks.
 */
ch_ret multi_hit( CHAR_DATA *ch, CHAR_DATA *victim, int dt )
{
    int     chance;
    int	    dual_bonus;
    ch_ret  retcode;

    if ( !ch || !victim || !ch->in_room )
      return rNONE;

    /* add timer if player is attacking another player */
    if ( !IS_NPC(ch) && !IS_NPC(victim) )
      add_timer( ch, TIMER_RECENTFIGHT, 20, NULL, 0 );

    if ( !IS_NPC(ch) && BV_IS_SET( ch->act, PLR_NICE ) && !IS_NPC( victim ) )
      return rNONE;

    if ( (retcode = one_hit( ch, victim, dt )) != rNONE )
      return retcode;

    if ( who_fighting( ch ) != victim || dt == gsn_backstab || dt == gsn_circle)
	return rNONE;
	
    /* Very high chance of hitting compared to chance of going berserk */
    /* 40% or higher is always hit.. don't learn anything here though. */
    /* -- Altrag */
    chance = IS_NPC(ch) ? 100 : (ch->pcdata->learned[gsn_berserk]*5/2);
    if ( IS_AFFECTED(ch, AFF_BERSERK) && number_percent() < chance )
      if ( (retcode = one_hit( ch, victim, dt )) != rNONE ||
            who_fighting( ch ) != victim )
        return retcode;

    if ( get_eq_char( ch, WEAR_DUAL_WIELD ) )
    {
      dual_bonus = IS_NPC(ch) ? (ch->skill_level[COMBAT_ABILITY] / 10) : (ch->pcdata->learned[gsn_dual_wield] / 10);
      chance = IS_NPC(ch) ? ch->top_level : ch->pcdata->learned[gsn_dual_wield];
      if ( number_percent( ) < chance )
      {
	learn_from_success( ch, gsn_dual_wield );
	retcode = one_hit( ch, victim, dt );
	if ( retcode != rNONE || who_fighting( ch ) != victim )
	    return retcode;
      }
      else
	learn_from_failure( ch, gsn_dual_wield );
    }
    else
      dual_bonus = 0;

    if ( ch->move < 10 )
      dual_bonus = -20;

    /*
     * NPC predetermined number of attacks			-Thoric
     */
    if ( IS_NPC(ch) && ch->numattacks > 0 )
    {
	for ( chance = 0; chance < ch->numattacks; chance++ )
	{
	   retcode = one_hit( ch, victim, dt );
	   if ( retcode != rNONE || who_fighting( ch ) != victim )
	     return retcode;
	}
	return retcode;
    }

    chance = IS_NPC(ch) ? ch->top_level
	   : (int) ((ch->pcdata->learned[gsn_second_attack]+dual_bonus)/1.5);
    if ( number_percent( ) < chance )
    {
	learn_from_success( ch, gsn_second_attack );
	retcode = one_hit( ch, victim, dt );
	if ( retcode != rNONE || who_fighting( ch ) != victim )
	    return retcode;
    }
    else
	learn_from_failure( ch, gsn_second_attack );

    chance = IS_NPC(ch) ? ch->top_level
	   : (int) ((ch->pcdata->learned[gsn_third_attack]+(dual_bonus*1.5))/2);
    if ( number_percent( ) < chance )
    {
	learn_from_success( ch, gsn_third_attack );
	retcode = one_hit( ch, victim, dt );
	if ( retcode != rNONE || who_fighting( ch ) != victim )
	    return retcode;
    }
    else
	learn_from_failure( ch, gsn_third_attack );

    chance = IS_NPC(ch) ? ch->top_level
	   : (int) ((ch->pcdata->learned[gsn_fourth_attack]+(dual_bonus*1.5))/2);
    if ( number_percent( ) < chance )
    {
	learn_from_success( ch, gsn_fourth_attack );
	retcode = one_hit( ch, victim, dt );
	if ( retcode != rNONE || who_fighting( ch ) != victim )
	    return retcode;
    }
    else
	learn_from_failure( ch, gsn_fourth_attack );

    chance = IS_NPC(ch) ? ch->top_level
	   : (int) ((ch->pcdata->learned[gsn_fifth_attack]+(dual_bonus*1.5))/2);
    if ( number_percent( ) < chance )
    {
	learn_from_success( ch, gsn_fifth_attack );
	retcode = one_hit( ch, victim, dt );
	if ( retcode != rNONE || who_fighting( ch ) != victim )
	    return retcode;
    }
    else
	learn_from_failure( ch, gsn_fifth_attack );

    retcode = rNONE;

    chance = IS_NPC(ch) ? (int) (ch->top_level / 4) : 0;
    if ( number_percent( ) < chance )
	retcode = one_hit( ch, victim, dt );

    if ( retcode == rNONE )
    {
        int move;

        if ( ch->in_room && !IS_AFFECTED(ch, AFF_FLYING)
        &&   !IS_AFFECTED(ch, AFF_FLOATING) )
        move = encumbrance( ch, movement_loss[UMIN(SECT_MAX-1, ch->in_room->sector_type)] );
        else
        move = encumbrance( ch, 1 );
        if ( ch->move )
        {
            ch->move = UMAX( 0, ch->move - move );
            gmcp_evt_char_vitals(ch);
        }
    }

    return retcode;
}


/*
 * Weapon types, haus
 */
int weapon_prof_bonus_check( CHAR_DATA *ch, OBJ_DATA *wield, int *gsn_ptr )
{
    int bonus;

    bonus = 0;	*gsn_ptr = -1;
    if ( !IS_NPC(ch) && wield )   
    {
	switch(get_first_weapon_flag(wield->objflags))
	{
	   default:	*gsn_ptr = -1;			break;
           case WEAPON_LIGHTSABER:      *gsn_ptr = gsn_lightsabers;     break;
           case WEAPON_BLADE:
           case WEAPON_VIBRO_AXE:
           case WEAPON_VIBRO_BLADE:	*gsn_ptr = gsn_vibro_blades;	break;
           case WEAPON_WHIP:	*gsn_ptr = gsn_flexible_arms;	break;
           case WEAPON_CLAW:	*gsn_ptr = gsn_talonous_arms;	break;
           case WEAPON_BLASTER:	*gsn_ptr = gsn_blasters;	break;
           case WEAPON_POLE:
           case WEAPON_BLUDGEON:	*gsn_ptr = gsn_bludgeons;	break;
           case WEAPON_BOWCASTER:	*gsn_ptr = gsn_bowcasters;	break;
           case WEAPON_FORCE_PIKE:	*gsn_ptr = gsn_force_pikes;	break;
	}
	if ( IS_VALID_SN(*gsn_ptr) )
	  bonus = (int) ( ch->pcdata->learned[*gsn_ptr] );
	else
	  *gsn_ptr = -1;

    }
    if ( IS_NPC(ch) && wield )   
          bonus = get_trust(ch);
    return bonus;
}

/*
 * Calculate the tohit bonus on the object and return RIS values.
 * -- Altrag
 */
int obj_hitroll( OBJ_DATA *obj )
{
	int tohit = 0;
	AFFECT_DATA *paf;
	
	for ( paf = obj->pIndexData->first_affect; paf; paf = paf->next )
		if ( paf->location == APPLY_HITROLL )
			tohit += paf->modifier;
	for ( paf = obj->first_affect; paf; paf = paf->next )
		if ( paf->location == APPLY_HITROLL )
			tohit += paf->modifier;
	return tohit;
}

/*
 * Offensive shield level modifier
 */
sh_int off_shld_lvl( CHAR_DATA *ch, CHAR_DATA *victim )
{
    sh_int lvl;

    if ( !IS_NPC(ch) )		/* players get much less effect */
    {
	lvl = UMAX( 1, (ch->skill_level[FORCE_ABILITY])  );
	if ( number_percent() + (victim->skill_level[COMBAT_ABILITY] - lvl) < 35 )
	  return lvl;
	else
	  return 0;
    }
    else
    {
	lvl = ch->top_level;
	if ( number_percent() + (victim->skill_level[COMBAT_ABILITY] - lvl) < 70 )
	  return lvl;
	else
	  return 0;
    }
}

static int highest_ris_plus_level(const FLAG_SET &flags)
{
    if (BV_IS_SET(flags, RIS_PLUS6)) return 6;
    if (BV_IS_SET(flags, RIS_PLUS5)) return 5;
    if (BV_IS_SET(flags, RIS_PLUS4)) return 4;
    if (BV_IS_SET(flags, RIS_PLUS3)) return 3;
    if (BV_IS_SET(flags, RIS_PLUS2)) return 2;
    if (BV_IS_SET(flags, RIS_PLUS1)) return 1;
    return 0;
}

/*
 * Convert weapon hitroll into a PLUS level. DV 4-7-26
 *
 * Old SMAUG code effectively treated hitroll as a rough PLUS value.
 * Clamp to 0..6 for RIS_PLUS1..RIS_PLUS6 handling.
 */
static int weapon_plus_level(const OBJ_DATA *wield)
{
    if (!wield)
        return 0;

    int plus = obj_hitroll(const_cast<OBJ_DATA*>(wield));
    return URANGE(0, plus, 6);
}

static void apply_blaster_stun( CHAR_DATA *ch, CHAR_DATA *victim )
{
    const int save_level = ris_save(victim, ch->skill_level[COMBAT_ABILITY], RIS_PARALYSIS);
    bool saved = save_level == 1000 || saves_para_petri(save_level, victim);
    if ( victim->was_stunned > 0 )
    {
        saved = true;
        --victim->was_stunned;
    }

    int chance = 100 - get_curr_con(victim) - victim->skill_level[COMBAT_ABILITY] / 2;
    chance -= !IS_NPC(ch) && !IS_NPC(victim) ? ch->game->get_sysdata()->stun_plr_vs_plr
                                           : ch->game->get_sysdata()->stun_regular;
    if ( saved || number_percent() >= URANGE(5, chance, 95) )
    {
        act(AT_BLUE, "Blue rings of energy from $N's blaster hit you but have little effect.", victim, NULL, ch, TO_CHAR);
        act(AT_BLUE, "Blue rings of energy from your blaster hit $N, but nothing seems to happen!", ch, NULL, victim, TO_CHAR);
        act(AT_BLUE, "Blue rings of energy from $n's blaster hit $N, but nothing seems to happen!", ch, NULL, victim, TO_NOTVICT);
        return;
    }

    WAIT_STATE(victim, PULSE_VIOLENCE);
    act(AT_BLUE, "Blue rings of energy from $N's blaster knock you down leaving you stunned!", victim, NULL, ch, TO_CHAR);
    act(AT_BLUE, "Blue rings of energy from your blaster strike $N, leaving $M stunned!", ch, NULL, victim, TO_CHAR);
    act(AT_BLUE, "Blue rings of energy from $n's blaster hit $N, leaving $M stunned!", ch, NULL, victim, TO_NOTVICT);
    stop_fighting(victim, TRUE);
    if ( IS_AFFECTED(victim, AFF_PARALYSIS) )
        return;

    AFFECT_DATA af;
    af.type = gsn_stun;
    af.location = APPLY_AC;
    af.modifier = 20;
    af.duration = 7;
    af.bitvector = AFF_PARALYSIS;
    affect_to_char(victim, &af);
    update_pos(victim);
    if ( IS_NPC(victim) )
    {
        start_hating(victim, ch);
        start_hunting(victim, ch);
        victim->was_stunned = 10;
    }
}


/*
 * Hit one guy once.
 */
ch_ret one_hit( CHAR_DATA *ch, CHAR_DATA *victim, int dt )
{
    OBJ_DATA *wield;
    int victim_ac;
    int thac0;
    int thac0_00;
    int thac0_32;
    int dam, x;
    int diceroll;
    unsigned int attacktype;
    int cnt;
    int	prof_bonus;
    int	prof_gsn;
    ch_ret retcode = rNONE;
                

    /*
     * Can't beat a dead char!
     * Guard against weird room-leavings.
     */
    if ( victim->position == POS_DEAD || ch->in_room != victim->in_room )
	return rVICT_DIED;
                  

    /*
     * Figure out the weapon doing the damage			-Thoric
     */
    if ( (wield = get_eq_char( ch, WEAR_DUAL_WIELD )) != NULL )
    {
       if ( dual_flip == FALSE )
       {
            dual_flip = TRUE;
            wield = get_eq_char( ch, WEAR_WIELD );
       }
       else
	        dual_flip = FALSE;
    }
    else
      wield = get_eq_char( ch, WEAR_WIELD );

    prof_bonus = weapon_prof_bonus_check( ch, wield, &prof_gsn );

    if ( ch->fighting		/* make sure fight is already started */
    &&   dt == TYPE_UNDEFINED
    &&   IS_NPC(ch)
    &&   ch->attacks != 0 )
    {
        cnt = 0;
        for ( ;; )
        {
            x = number_range( 0, 6 );
            attacktype = 1U << x;
            if ( IS_SET( ch->attacks, attacktype ) )
                break;
            if ( cnt++ > 16 )
            {
                attacktype = 0;
                break;
            }
        }
        if ( attacktype == ATCK_BACKSTAB )
            attacktype = 0;
        if ( wield && number_percent( ) > 25 )
            attacktype = 0;
        switch ( attacktype )
        {
            case ATCK_PUNCH:
                global_retcode = rNONE;
                do_punch( ch, "" );
                return global_retcode;
            case ATCK_KICK:
                global_retcode = rNONE;
                do_kick( ch, "" );
                return global_retcode;
            default:
                break;
        }
    }

    if ( dt == TYPE_UNDEFINED )
    {
        dt = TYPE_HIT;
        if ( wield && wield->item_type == ITEM_WEAPON )
        {
            const size_t weapon_flag = get_first_weapon_flag(wield->objflags);
            if ( weapon_flag != static_cast<size_t>(-1) )
                dt += static_cast<int>(weapon_flag);
        }
    }

    /*
     * Calculate to-hit-armor-class-0 versus armor.
     */
    thac0_00 = 20;
    thac0_32 = 10;
    thac0     = interpolate( ch->skill_level[COMBAT_ABILITY] , thac0_00, thac0_32 ) - GET_HITROLL(ch);
    victim_ac = (int) (GET_AC(victim) / 10);

    /* if you can't see what's coming... */
    if ( wield && !can_see_obj( victim, wield) )
	victim_ac += 1;
    if ( !can_see( ch, victim ) )
	victim_ac -= 4;

    if ( ch->race == RACE_DEFEL )
        victim_ac += 2; 

    if ( !IS_AWAKE ( victim ) )
        victim_ac += 5;
    
    /* Weapon proficiency bonus */
    victim_ac += prof_bonus/20;

    /*
     * The moment of excitement!
     */
    diceroll = number_range( 1,20 );

    if ( diceroll == 1
    || ( diceroll < 20 && diceroll < thac0 - victim_ac ) )
    {
	/* Miss. */
	if ( prof_gsn != -1 )
	  learn_from_failure( ch, prof_gsn );
	damage( ch, victim, 0, dt );
	tail_chain( ch->game );
	return rNONE;
    }

    /*
     * Hit.
     * Calc damage.
     */

    if ( !wield )       /* dice formula fixed by Thoric */
	dam = number_range( ch->barenumdie, ch->baresizedie * ch->barenumdie );
    else
	dam = number_range( wield->value[1], wield->value[2] );
	
    /*
     * Bonuses.
     */
     
    dam += GET_DAMROLL(ch);
    
    if ( prof_bonus )
      dam *= ( 1 + prof_bonus / 100 );
    

    if ( !IS_NPC(ch) && ch->pcdata->learned[gsn_enhanced_damage] > 0 )
    {
	dam += (int) (dam * ch->pcdata->learned[gsn_enhanced_damage] / 120);
	learn_from_success( ch, gsn_enhanced_damage );
    }
    
    
    if ( !IS_AWAKE(victim) )
	dam *= 2;
    if ( dt == gsn_backstab )
	dam *= (2 + URANGE( 2, ch->skill_level[HUNTING_ABILITY] - (victim->skill_level[COMBAT_ABILITY]/4), 30 ) / 8);
 
    if ( dt == gsn_circle )
 	dam *= (2 + URANGE( 2, ch->skill_level[HUNTING_ABILITY] - (victim->skill_level[COMBAT_ABILITY]/2), 30 ) / 16); 
    
    int weapon_plus = 0; // Replaced the RIS_PLUS logic with a weapon plus level based on hitroll, as BitSet's would break the old version DV 4-7-26

    if (wield)
    {
        if (BV_IS_SET(wield->objflags, ITEM_MAGIC))
            dam = ris_damage(victim, dam, RIS_MAGIC);
        else
            dam = ris_damage(victim, dam, RIS_NONMAGIC);

        weapon_plus = weapon_plus_level(wield);
    }
    else
    {
        dam = ris_damage(victim, dam, RIS_NONMAGIC);
    }

    /* Check RIS_PLUSx against weapon plus level */
    if (dam > 0)
    {
        const int imm_plus = highest_ris_plus_level(victim->immune);
        const int res_plus = highest_ris_plus_level(victim->resistant);
        const int sus_plus = highest_ris_plus_level(victim->susceptible);

        int mod = 10; /* 10 = normal damage */

        /*
        * Immunity/resistance to PLUSN means weapons of PLUSN or less are affected.
        * Susceptibility to PLUSN means weapons of PLUSN or greater do extra damage.
        */
        if (weapon_plus > 0)
        {
            if (imm_plus >= weapon_plus)
                mod -= 10;   /* immune */

            if (res_plus >= weapon_plus)
                mod -= 2;    /* resist = 80% */

            if (sus_plus > 0 && sus_plus <= weapon_plus)
                mod += 2;    /* susceptible = 120% */
        }

        if (mod <= 0)
            dam = -1;
        else if (mod != 10)
            dam = (dam * mod) / 10;
    }
    
    const bool immune = dam == -1;
    
    /* 
      * check to see if weapon is charged 
      */
     
     if ( dt == (TYPE_HIT + WEAPON_BLASTER ) && wield && wield->item_type == ITEM_WEAPON )
     {
        const int minimum_charge = wield->blaster_setting == BLASTER_STUN ? 3 : 1;
        if ( wield->value[4] < minimum_charge )
     	{ 
            act( AT_YELLOW, "$n points their blaster at you but nothing happens.",  ch, NULL, victim, TO_VICT    );
            act( AT_YELLOW, "*CLICK* ... your blaster needs a new ammunition cell!", ch, NULL, victim, TO_CHAR    );            
            if ( IS_NPC(ch) )
     	    {
     	        do_remove( ch, wield->name );
     	    }
            return rNONE;    	    
     	}
     	else if ( wield->blaster_setting == BLASTER_FULL && wield->value[4] >=5 )
        {
     	    dam = (int) (dam*1.5 );
     	    wield->value[4] -= 5;
     	}
     	else if ( wield->blaster_setting == BLASTER_HIGH && wield->value[4] >=4 )
        {
     	    dam =  (int) (dam*1.25);
     	    wield->value[4] -= 4;
     	}
     	else if ( wield->blaster_setting == BLASTER_NORMAL && wield->value[4] >=3 )
     	{
     	    wield->value[4] -= 3;
     	}
        else if ( wield->blaster_setting == BLASTER_STUN )
        {
     	    dam /= 10;
     	    wield->value[4] -= 3;
            if ( !immune )
                apply_blaster_stun(ch, victim);
        }
        else if ( wield->blaster_setting == BLASTER_HALF && wield->value[4] >=2 )    
        {
     	    dam =  (int) (dam*0.75);
     	    wield->value[4] -= 2;
     	}
        else    
        {
     	    dam = (int) (dam*0.5);
     	    wield->value[4] -= 1;
     	}
     
     }
    else if ( 
              dt == (TYPE_HIT + WEAPON_VIBRO_BLADE )
              && wield && wield->item_type == ITEM_WEAPON 
            )
     {
     	if ( wield->value[4] < 1  )
     	{ 
            act( AT_YELLOW, "Your vibro-blade needs recharging ...", ch, NULL, victim, TO_CHAR    );            
            dam /= 3;    	    
     	}
     }
     else if ( 
              dt == (TYPE_HIT + WEAPON_FORCE_PIKE )
              && wield && wield->item_type == ITEM_WEAPON 
            )
     {
     	if ( wield->value[4] < 1  )
     	{ 
            act( AT_YELLOW, "Your force-pike needs recharging ...", ch, NULL, victim, TO_CHAR    );            
            dam /= 2;    	    
     	}
     	else 
     	    wield->value[4]--;
     }
    else if ( 
              dt == (TYPE_HIT + WEAPON_LIGHTSABER )
              && wield && wield->item_type == ITEM_WEAPON 
            )
     {
     	if ( wield->value[4] < 1  )
     	{ 
            act( AT_YELLOW, "$n waves a dead hand grip around in the air.",  ch, NULL, victim, TO_VICT    );
            act( AT_YELLOW, "You need to recharge your lightsaber ... it seems to be lacking a blade.", ch, NULL, victim, TO_CHAR    );            
     	    if ( IS_NPC(ch) )
     	    {
     	        do_remove( ch, wield->name );
     	    }  
     	    return rNONE;
     	}
     }
     else if ( dt == (TYPE_HIT + WEAPON_BOWCASTER ) && wield && wield->item_type == ITEM_WEAPON )
     {
     	if ( wield->value[4] < 1  )
     	{ 
            act( AT_YELLOW, "$n points their bowcaster at you but nothing happens.",  ch, NULL, victim, TO_VICT    );
            act( AT_YELLOW, "*CLICK* ... your bowcaster needs a new bolt cartridge!", ch, NULL, victim, TO_CHAR    );            
            if ( IS_NPC(ch) )
     	    {
     	        do_remove( ch, wield->name );
     	    }
            return rNONE;    	    
     	}
     	else
          wield->value[4]--;
     }
     
    /* immune to damage */
    if ( immune )
    {
	if ( IS_VALID_SN(dt) )
	{
	    SKILLTYPE *skill = skill_table[dt];
	    bool found = FALSE;

	    if ( skill->imm_char && skill->imm_char[0] != '\0' )
	    {
		act( AT_HIT, skill->imm_char, ch, NULL, victim, TO_CHAR );
		found = TRUE;
	    }
	    if ( skill->imm_vict && skill->imm_vict[0] != '\0' )
	    {
		act( AT_HITME, skill->imm_vict, ch, NULL, victim, TO_VICT );
		found = TRUE;
	    }
	    if ( skill->imm_room && skill->imm_room[0] != '\0' )
	    {
		act( AT_ACTION, skill->imm_room, ch, NULL, victim, TO_NOTVICT );
		found = TRUE;
	    }
	    if ( found )
	      return rNONE;
	}
	return damage( ch, victim, 0, dt );
    }

    dam = UMAX(1, dam);
    if ( prof_gsn != -1 )
        learn_from_success( ch, prof_gsn );

    const bool arena = victim->in_room && BV_IS_SET(victim->in_room->room_flags, ROOM_ARENA);
    if ( (retcode = damage( ch, victim, dam, dt )) != rNONE )
      return retcode;
    if ( char_died(ch) )
      return rCHAR_DIED;
    if ( char_died(victim) )
      return rVICT_DIED;

    retcode = rNONE;
    if ( ch->in_room != victim->in_room
    ||   (arena && who_fighting(ch) != victim && who_fighting(victim) != ch) )
      return retcode;

    /*
        * Weapon spell support            -Thoric
        * Each successful hit casts a spell
        * Adjusted for FUSS - DV 3-14-26
        */
   if( wield && !obj_extracted(wield) && !BV_IS_SET( victim->immune, RIS_MAGIC )
   &&  ( !victim->in_room || !BV_IS_SET( victim->in_room->room_flags, ROOM_NO_MAGIC ) ) )
   {
      AFFECT_DATA *aff;

      if ( wield->pIndexData )
         for( aff = wield->pIndexData->first_affect; aff; aff = aff->next )
            if( aff->location == APPLY_WEAPONSPELL && IS_VALID_SN( aff->modifier ) && skill_table[aff->modifier]->spell_fun )
            {
               retcode = ( *skill_table[aff->modifier]->spell_fun ) ( aff->modifier, ( wield->level + 3 ) / 3, ch, victim );
               if( retcode == rSPELL_FAILED ) retcode = rNONE; // Luc, 6/11/2007
               if( retcode != rNONE || char_died( ch ) || char_died( victim ) || obj_extracted( wield ) )
                  return retcode;
            }

      if ( !obj_extracted( wield ) )
         for( aff = wield->first_affect; aff; aff = aff->next )
            if( aff->location == APPLY_WEAPONSPELL && IS_VALID_SN( aff->modifier ) && skill_table[aff->modifier]->spell_fun )
            {
               retcode = ( *skill_table[aff->modifier]->spell_fun ) ( aff->modifier, ( wield->level + 3 ) / 3, ch, victim );
               if( retcode == rSPELL_FAILED ) retcode = rNONE; // Luc, 6/11/2007
               if( retcode != rNONE || char_died( ch ) || char_died( victim ) || obj_extracted( wield ) )
                  return retcode;
            }
   }

    /*
     * magic shields that retaliate				-Thoric
     */
    if ( IS_AFFECTED( victim, AFF_FIRESHIELD )
    &&  !IS_AFFECTED( ch, AFF_FIRESHIELD ) )
	retcode = spell_fireball( gsn_fireball, off_shld_lvl(victim, ch), victim, ch );
    if ( retcode != rNONE || char_died(ch) || char_died(victim) )
      return retcode;

    if ( retcode != rNONE || char_died(ch) || char_died(victim) )
      return retcode;

    if ( IS_AFFECTED( victim, AFF_SHOCKSHIELD )
    &&  !IS_AFFECTED( ch, AFF_SHOCKSHIELD ) )
	retcode = spell_lightning_bolt( gsn_lightning_bolt, off_shld_lvl(victim, ch), victim, ch );
    if ( retcode != rNONE || char_died(ch) || char_died(victim) )
      return retcode;

    /*
     *   folks with blasters move and snipe instead of getting neatin up in one spot.
     */
     if ( IS_NPC(victim) )
     {
         OBJ_DATA *twield;
         
         twield = get_eq_char( victim, WEAR_WIELD );                 
         if ( twield != NULL && BV_IS_SET(twield->objflags, WEAPON_BLASTER) && get_cover( victim ) == TRUE ) 
         {
               start_hating( victim, ch );
	       start_hunting( victim, ch );
         }
     }
     
    tail_chain( ch->game);
    return retcode;
}

/*
 * Calculate damage based on resistances, immunities and suceptibilities
 *					-Thoric
 */
sh_int ris_damage( CHAR_DATA *ch, sh_int dam, int ris )
{
   sh_int modifier;

   modifier = 10;
   if ( BV_IS_SET(ch->immune, ris ) )
     modifier -= 10;
   if ( BV_IS_SET(ch->resistant, ris ) )
     modifier -= 2;
   if ( BV_IS_SET(ch->susceptible, ris ) )
     modifier += 2;
   if ( modifier <= 0 )
     return -1;
   if ( modifier == 10 )
     return dam;
   return (dam * modifier) / 10;
}

/* Inflict damage from a hit and start fighting */
ch_ret damage(CHAR_DATA *ch, CHAR_DATA *victim, int dam, int dt)
{
	return damage_optional_fighting(ch,victim,dam,dt,1);
}

/* Inflict damage from a hit but don't start fighting */
ch_ret damage_no_fighting(CHAR_DATA *ch, CHAR_DATA *victim, int dam, int dt)
{
	return damage_optional_fighting(ch,victim,dam,dt,0);
}
/*
 * Inflict damage from a hit.
 */
ch_ret damage_optional_fighting( CHAR_DATA *ch, CHAR_DATA *victim, int dam, int dt, bool bool_start_fighting )
{
    char buf1[MAX_STRING_LENGTH]; // Needed for do_fun command
    sh_int dameq;
    bool npcvict;
    bool loot;
    int  xp_gain;
    OBJ_DATA *damobj;
    ch_ret retcode = rNONE;
    sh_int dampmod;
    CHAR_DATA *gch;

    int init_gold, new_gold, gold_diff;

    retcode = rNONE;

    if ( !ch )
    {
	bug( "Damage: null ch!" );
	return rERROR;
    }
    if ( !victim )
    {
	bug( "Damage: null victim!" );
	return rVICT_DIED;
    }

    if ( victim->position == POS_DEAD )
	return rVICT_DIED;

    npcvict = IS_NPC(victim);

    /*
     * Check damage types for RIS				-Thoric
     */
    if ( dam && dt != TYPE_UNDEFINED )
    {
	if ( IS_FIRE(dt) )
	  dam = ris_damage(victim, dam, RIS_FIRE);
	else
	if ( IS_COLD(dt) )
	  dam = ris_damage(victim, dam, RIS_COLD);
	else
	if ( IS_ACID(dt) )
	  dam = ris_damage(victim, dam, RIS_ACID);
	else
	if ( IS_ELECTRICITY(dt) )
	  dam = ris_damage(victim, dam, RIS_ELECTRICITY);
	else
	if ( IS_ENERGY(dt) || dt == ( TYPE_HIT + WEAPON_BLASTER ) || dt == ( TYPE_HIT + WEAPON_BOWCASTER ))
	  dam = ris_damage(victim, dam, RIS_ENERGY);
	else
	if ( IS_DRAIN(dt) )
	  dam = ris_damage(victim, dam, RIS_DRAIN);
	else
	if ( dt == gsn_poison || IS_POISON(dt) )
	  dam = ris_damage(victim, dam, RIS_POISON);
	else
	if ( dt == (TYPE_HIT + WEAPON_POLE) || dt == (TYPE_HIT + WEAPON_BLUDGEON) )
	  dam = ris_damage(victim, dam, RIS_BLUNT);
	else
	if ( dt == (TYPE_HIT + WEAPON_VIBRO_BLADE) || dt == (TYPE_HIT + WEAPON_FORCE_PIKE)
	||   dt == (TYPE_HIT + WEAPON_BLADE) )
	  dam = ris_damage(victim, dam, RIS_PIERCE);
	else
	if ( dt == (TYPE_HIT + WEAPON_VIBRO_AXE) || dt == (TYPE_HIT + WEAPON_LIGHTSABER)
	||   dt == (TYPE_HIT + WEAPON_WHIP) || dt == (TYPE_HIT + WEAPON_CLAW) )
	  dam = ris_damage(victim, dam, RIS_SLASH);

	if ( dam == -1 )
	{
	    if ( dt >= 0 && dt < top_sn )
	    {
		bool found = FALSE;
		SKILLTYPE *skill = skill_table[dt];

		if ( skill->imm_char && skill->imm_char[0] != '\0' )
		{
		   act( AT_HIT, skill->imm_char, ch, NULL, victim, TO_CHAR );
		   found = TRUE;
		}
		if ( skill->imm_vict && skill->imm_vict[0] != '\0' )
		{
		   act( AT_HITME, skill->imm_vict, ch, NULL, victim, TO_VICT );
		   found = TRUE;
		}
		if ( skill->imm_room && skill->imm_room[0] != '\0' )
		{
		   act( AT_ACTION, skill->imm_room, ch, NULL, victim, TO_NOTVICT );
		   found = TRUE;
		}
		if ( found )
		   return rNONE;
	    }
	    dam = 0;
	}
    }

    if ( dam && npcvict && ch != victim )
    {
	if ( !BV_IS_SET( victim->act, ACT_SENTINEL ) )
 	{
	   if ( victim->hunting )
	   {
	     if ( victim->hunting->who != ch )
	     {
		STRFREE( victim->hunting->name );
		victim->hunting->name = QUICKLINK( ch->name );
		victim->hunting->who  = ch;
	     }
           }
	   else
	     start_hunting( victim, ch );
	}

      if ( victim->hating )
      {
	if ( victim->hating->who != ch )
	{
	   STRFREE( victim->hating->name );
	   victim->hating->name = QUICKLINK( ch->name );
	   victim->hating->who  = ch;
	}
      }
      else
	start_hating( victim, ch );
    }

    if ( victim != ch )
    {
	/*
	 * Certain attacks are forbidden.
	 * Most other attacks are returned.
	 */
	if ( is_safe( ch, victim ) )
	    return rNONE;


	if ( victim->position > POS_STUNNED )
	{
	    if ( (!victim->fighting) && bool_start_fighting)
		set_fighting( victim, ch );
	    if ( victim->fighting )
		victim->position = POS_FIGHTING;
	}

	if ( victim->position > POS_STUNNED )
	{
	    if ( (!ch->fighting) && bool_start_fighting)
		set_fighting( ch, victim );

	    /*
	     * If victim is charmed, ch might attack victim's master.
	     */
	    if ( IS_NPC(ch)
	    &&   npcvict
	    &&   IS_AFFECTED(victim, AFF_CHARM)
	    &&   victim->master
	    &&   victim->master->in_room == ch->in_room
	    &&   number_bits( 3 ) == 0 )
	    {
		stop_fighting( ch, FALSE );
		retcode = multi_hit( ch, victim->master, TYPE_UNDEFINED );
		return retcode;
	    }
	}


	/*
	 * More charm stuff.
	 */
	if ( victim->master == ch )
	    stop_follower( victim );

       
	/*
	 * Inviso attacks ... not.
	 */
	if ( IS_AFFECTED(ch, AFF_INVISIBLE))
	{
	    affect_strip( ch, gsn_invis );
	    affect_strip( ch, gsn_mass_invis );
	    BV_REMOVE_BIT( ch->affected_by, AFF_INVISIBLE );
	act( AT_MAGIC, "$n fades into existence.", ch, NULL, NULL, TO_ROOM );
	}

	/* Take away Hide */
	if ( IS_AFFECTED(ch, AFF_HIDE) && ch->race != RACE_DEFEL )
	     BV_REMOVE_BIT(ch->affected_by, AFF_HIDE);
	/*
	 * Damage modifiers.
	 */
	if ( IS_AFFECTED(victim, AFF_SANCTUARY) )
	    dam /= 2;

	if ( IS_AFFECTED(victim, AFF_PROTECT) && IS_EVIL(ch) )
	    dam -= (int) (dam / 4);

	if ( dam < 0 )
	    dam = 0;

	/*
	 * Check for disarm, trip, parry, and dodge.
	 */
	if ( dt >= TYPE_HIT )
	{
	    if ( IS_NPC(ch)
	    &&   IS_SET( ch->defenses, DFND_DISARM )
	    &&   number_percent( ) < ch->skill_level[COMBAT_ABILITY] / 2 )
	    {
		disarm( ch, victim );
		if ( char_died(ch) )
		    return rCHAR_DIED;
		if ( char_died(victim) )
		    return rVICT_DIED;
	    }

	    if ( IS_NPC(ch)
	    &&   IS_SET( ch->attacks, ATCK_TRIP )
	    &&   number_percent( ) < ch->skill_level[COMBAT_ABILITY] )
	    {
		trip( ch, victim );
		if ( char_died(ch) )
		    return rCHAR_DIED;
		if ( char_died(victim) )
		    return rVICT_DIED;
	    }

	    if ( check_parry( ch, victim ) )
		return rNONE;
	    if ( check_dodge( ch, victim ) )
		return rNONE;
	}
     
     
     
    /*
     * Check control panel settings and modify damage
     */
    if ( IS_NPC(ch) )
    {
	if ( npcvict )
	  dampmod = ch->game->get_sysdata()->dam_mob_vs_mob;
	else
	  dampmod = ch->game->get_sysdata()->dam_mob_vs_plr;
    }
    else
    {
	if ( npcvict )
	  dampmod = ch->game->get_sysdata()->dam_plr_vs_mob;
	else
	  dampmod = ch->game->get_sysdata()->dam_plr_vs_plr;
    }
    if ( dampmod > 0 )
      dam = ( dam * dampmod ) / 100;

//	dam_message( ch, victim, dam, dt ); // Send this later DV 3-13-26
    }


    /*
     * Code to handle equipment getting damaged, and also support  -Thoric
     * bonuses/penalties for having or not having equipment where hit
     */
    if (dam > 10 && dt != TYPE_UNDEFINED)
    {
	/* get a random body eq part */
	dameq  = number_range(WEAR_LIGHT, WEAR_EYES);
	damobj = get_eq_char(victim, dameq);
	if ( damobj )
	{
	  if ( dam > get_obj_resistance(damobj) )
	  {
	     set_cur_obj(damobj);
	     damage_obj(damobj);
	  }
	  dam -= 5;  /* add a bonus for having something to block the blow */
	}
	else
	  dam += 5;  /* add penalty for bare skin! */
    }

    {
	OBJ_DATA *wield;

	if( (wield = get_eq_char(ch,WEAR_WIELD) ) != NULL )
	{
	   if( BV_IS_SET(wield->objflags,ITEM_TWO_HANDS) )
	   {
		if( ch->perm_dex < URANGE( 1, (wield->weight/25)%25, 25 ) )
			dam /= 2;
	   }
	}
    }

   if( ch != victim ) // It's later! DV 3-13-26
      dam_message( ch, victim, dam, dt );

    /*
     * Hurt the victim.
     * Inform the victim of his new state.
     */

    victim->hit -= dam;

    /*
     * Get experience based on % of damage done			-Thoric
     */
    if ( dam && ch != victim
    &&  !IS_NPC(ch) && ch->fighting && ch->fighting->xp )
    {
	xp_gain = (int) (xp_compute( ch, victim ) * 0.1 * dam) / UMAX( 1, victim->max_hit );
	gain_exp( ch, xp_gain, COMBAT_ABILITY );
    }

    if( !IS_NPC(victim) && victim->top_level >= LEVEL_IMMORTAL && victim->hit < 1)
      victim->hit = 1;

    if ( victim->in_room && BV_IS_SET(victim->in_room->room_flags, ROOM_ARENA) && victim->hit < 1) {
      stop_fighting(victim, TRUE);
      remove_from_arena(victim);
      if ( char_died(ch) )
          return rCHAR_DIED;
      if ( char_died(victim) )
          return rVICT_DIED;
      if ( victim->hit < 1 )
          victim->hit = UMAX(1, victim->max_hit);
      update_pos(victim);
      gmcp_evt_char_vitals(victim);
      return rNONE;
    }

    if ( IS_NPC(victim) && BV_IS_SET(victim->act,ACT_IMMORTAL) )
      victim->hit = victim->max_hit;

    /* Make sure newbies dont die */

    if (!IS_NPC(victim) && NOT_AUTHED(victim) && victim->hit < 1)
	victim->hit = 1;

    if ( dam > 0 && dt > TYPE_HIT
    && !IS_AFFECTED( victim, AFF_POISON )
    &&  is_wielding_poisoned( ch )
    && !BV_IS_SET( victim->immune, RIS_POISON )
    && !saves_poison_death( ch->skill_level[COMBAT_ABILITY], victim ) )
    {
	AFFECT_DATA af;

	af.type      = gsn_poison;
	af.duration  = 20;
	af.location  = APPLY_STR;
	af.modifier  = -2;
	af.bitvector = AFF_POISON;
	affect_join( victim, &af );
	ch->mental_state = URANGE( 20, ch->mental_state + 2, 100 );
    }

    if ( !npcvict
    &&   get_trust(victim) >= LEVEL_IMMORTAL
    &&	 get_trust(ch)	   >= LEVEL_IMMORTAL
    &&   victim->hit < 1 )
	victim->hit = 1;
    update_pos( victim );

    switch( victim->position )
    {
    case POS_MORTAL:
	act( AT_DYING, "$n is mortally wounded, and will die soon, if not aided.",
	    victim, NULL, NULL, TO_ROOM );
	send_to_char( "&RYou are mortally wounded, and will die soon, if not aided.",victim);
	break;

    case POS_INCAP:
	act( AT_DYING, "$n is incapacitated and will slowly die, if not aided.",
	    victim, NULL, NULL, TO_ROOM );
	send_to_char( "&RYou are incapacitated and will slowly die, if not aided.",victim);
	break;

    case POS_STUNNED:
        if ( !IS_AFFECTED( victim, AFF_PARALYSIS ) )
        {
	  act( AT_ACTION, "$n is stunned, but will probably recover.",
	    victim, NULL, NULL, TO_ROOM );
	  send_to_char( "&RYou are stunned, but will probably recover.",victim);
	}
	break;

    case POS_DEAD:
	if ( dt >= 0 && dt < top_sn )
	{
	    SKILLTYPE *skill = skill_table[dt];

	    if ( skill->die_char && skill->die_char[0] != '\0' )
	      act( AT_DEAD, skill->die_char, ch, NULL, victim, TO_CHAR );
	    if ( skill->die_vict && skill->die_vict[0] != '\0' )
	      act( AT_DEAD, skill->die_vict, ch, NULL, victim, TO_VICT );
	    if ( skill->die_room && skill->die_room[0] != '\0' )
	      act( AT_DEAD, skill->die_room, ch, NULL, victim, TO_NOTVICT );
	}
	if ( IS_NPC(victim) && BV_IS_SET( victim->act, ACT_NOKILL )  )
	   act( AT_YELLOW, "$n flees for $s life ... barely escaping certain death!", victim, 0, 0, TO_ROOM );
	else if ( (IS_NPC(victim) && BV_IS_SET( victim->act, ACT_DROID ) ) || (!IS_NPC(victim) && victim->race == RACE_DROID ) )
	   act( AT_DEAD, "$n EXPLODES into many small pieces!", victim, 0, 0, TO_ROOM );
	else
	   act( AT_DEAD, "$n is DEAD!", victim, 0, 0, TO_ROOM );
	send_to_char( "&WYou have been KILLED!\n", victim);
	break;

    default:
	if ( dam > victim->max_hit / 4 )
	{
	   act( AT_HURT, "That really did HURT!", victim, 0, 0, TO_CHAR );
	   if ( number_bits(3) == 0 )
		worsen_mental_state( ch, 1 );
	}
	if ( victim->hit < victim->max_hit / 4 )

	{
	   act( AT_DANGER, "You wish that your wounds would stop BLEEDING so much!",
		victim, 0, 0, TO_CHAR );
	   if ( number_bits(2) == 0 )
		worsen_mental_state( ch, 1 );
	}
	break;
    }

    /*
     * Sleep spells and extremely wounded folks.
     */
    if ( !IS_AWAKE(victim)		/* lets make NPC's not slaughter PC's */
    &&   !IS_AFFECTED( victim, AFF_PARALYSIS ) )
    {
	if ( victim->fighting
	&&   victim->fighting->who->hunting
	&&   victim->fighting->who->hunting->who == victim )
	   stop_hunting( victim->fighting->who );

	if ( victim->fighting
	&&   victim->fighting->who->hating
	&&   victim->fighting->who->hating->who == victim )
	   stop_hating( victim->fighting->who );

	stop_fighting( victim, TRUE );
    }
    
    if ( victim->hit <=0 && !IS_NPC(victim))
    {
       OBJ_DATA *obj;
       OBJ_DATA *obj_next;
//     int cnt=0;
    
//     BV_REMOVE_BIT( victim->act, PLR_ATTACKER ); Removed to add PLR_DONTAUTOFUEL
       
       stop_fighting( victim, TRUE );
       
       if ( ( obj = get_eq_char( victim, WEAR_DUAL_WIELD ) ) != NULL )
          unequip_char( victim, obj );
       if ( ( obj = get_eq_char( victim, WEAR_WIELD ) ) != NULL )
          unequip_char( victim, obj );
       if ( ( obj = get_eq_char( victim, WEAR_HOLD ) ) != NULL )
          unequip_char( victim, obj );
       if ( ( obj = get_eq_char( victim, WEAR_MISSILE_WIELD ) ) != NULL )
          unequip_char( victim, obj );
       if ( ( obj = get_eq_char( victim, WEAR_LIGHT ) ) != NULL )
          unequip_char( victim, obj );
       
        for ( obj = victim->first_carrying; obj; obj = obj_next )
	{
	    obj_next = obj->next_content;

	    if ( obj->wear_loc == WEAR_NONE )
	    {
		if ( obj->pIndexData->progtypes & DROP_PROG && obj->count > 1 ) 
		{
//		   ++cnt;
		   separate_obj( obj );
		   obj_from_char( obj );
		   if ( !obj_next )
		     obj_next = victim->first_carrying;
		}
		else
		{
//		   cnt += obj->count;
		   obj_from_char( obj );
		}
		act( AT_ACTION, "$n drops $p.", victim, obj, NULL, TO_ROOM );
		act( AT_ACTION, "You drop $p.", victim, obj, NULL, TO_CHAR );
		if ( victim->in_room )
		    obj = obj_to_room( obj, victim->in_room );
		else
		    extract_obj( obj );
	    }
	}
         
       if ( IS_NPC( ch ) && !IS_NPC( victim ) )
       {   
           long lose_exp;    
           lose_exp = UMAX( ( victim->experience[COMBAT_ABILITY] - exp_level( victim->skill_level[COMBAT_ABILITY] ) ) , 0 );
           ch_printf( victim, "You lose %ld experience.\n", lose_exp ); 
           victim->experience[COMBAT_ABILITY] -= lose_exp; 
       }
              
      add_timer( victim, TIMER_RECENTFIGHT, 100, NULL, 0 );

    }
       
    /*
     * Payoff for killing things.
     */
    if ( victim->position == POS_DEAD )
    {
	group_gain( ch, victim );
        
	if ( !npcvict )
	{

	}
	else
      if( !IS_NPC( ch ) && IS_NPC( victim ) )		/* keep track of mob vnum killed */
	    add_kill( ch, victim );
    /*
    * Add to kill tracker for grouped chars, as well. -Halcyon/FUSS (DV added 3-13-26)
    */
    if ( !char_died(ch) && ch->in_room )
    {
        for( gch = ch->in_room->first_person; gch; gch = gch->next_in_room )
            if( is_same_group( gch, ch ) && !IS_NPC(gch) && gch != ch )
                add_kill( gch, victim );
    }

   check_killer( ch, victim );

	if ( !IS_NPC( ch ) && ch->pcdata->clan )
	   update_member( ch );
         if ( !IS_NPC( victim ) && victim->pcdata->clan )
           update_member( victim );

	if ( victim->in_room != ch->in_room || !IS_NPC(victim) || !BV_IS_SET( victim->act, ACT_NOKILL )  )
	   loot = legal_loot( ch, victim );
        else
           loot = FALSE;
        
	gmcp_evt_char_vitals(victim);
	set_cur_char(victim);
	raw_kill( ch, victim, !loot );
	if ( char_died(ch) )
	   return rCHAR_DIED;
	if ( !char_died(victim) && victim->hit > 0 )
	{
	    update_pos(victim);
	    gmcp_evt_char_vitals(victim);
	    return rNONE;
	}

	if ( !IS_NPC(ch) && loot )
	{
	   /* Autogold by Scryn 8/12 */
	    if ( BV_IS_SET(ch->act, PLR_AUTOGOLD) )
	    {
		init_gold = ch->gold;
		do_get( ch, "credits corpse" );
		if ( char_died(ch) )
		    return rCHAR_DIED;
		new_gold = ch->gold;
		gold_diff = (new_gold - init_gold);
		if (gold_diff > 0)
                {
                  SPRINTF(buf1,"%d",gold_diff);
		  do_split( ch, buf1 );
		} 
	    }
	    if ( BV_IS_SET(ch->act, PLR_AUTOLOOT) )
		do_get( ch, "all corpse" );
	    else
		do_look( ch, "in corpse" );
	    if ( char_died(ch) )
		return rCHAR_DIED;

	    if ( BV_IS_SET(ch->act, PLR_AUTOSAC) )
		do_sacrifice( ch, "corpse" );
	}
    if (IS_NPC(ch) && loot)
    {
        do_get( ch, "credits corpse" );
        if ( char_died(ch) )
            return rCHAR_DIED;
        do_get( ch, "all corpse" );
        if ( char_died(ch) )
            return rCHAR_DIED;
        if( ch->in_room && ch->in_room->area )
        {
        boost_economy( ch->in_room->area, ch->gold / 5 );
        ch->gold /= 5;
        }
    }

	if ( char_died(ch) )
	   return rCHAR_DIED;
	if ( BV_IS_SET( ch->game->get_sysdata()->save_flags, SV_KILL ) )
	   save_char_obj( ch );
	return rVICT_DIED;
    }

    if ( victim == ch )
	return rNONE;

    /*
     * Take care of link dead people.
     */
    if ( !npcvict && !victim->desc && !victim->switched )
    {
	if ( number_range( 0, victim->wait ) == 0)
	{
	    do_flee( victim, "" );
	    if ( char_died(victim) ) return rVICT_DIED;
	    do_flee( victim, "" );
	    if ( char_died(victim) ) return rVICT_DIED;
	    do_flee( victim, "" );
	    if ( char_died(victim) ) return rVICT_DIED;
	    do_flee( victim, "" );
	    if ( char_died(victim) ) return rVICT_DIED;
	    do_flee( victim, "" );
	    if ( char_died(victim) ) return rVICT_DIED;
	    do_hail( victim, "" );
	    if ( char_died(victim) ) return rVICT_DIED;
	    do_quit( victim, "" );
	    return char_died(victim) ? rVICT_DIED : rNONE;
	}
    }

    /*
     * Wimp out?
     */
    if ( npcvict && dam > 0 )
    {
	if ( ( BV_IS_SET(victim->act, ACT_WIMPY) && number_bits( 1 ) == 0
	&&   victim->hit < victim->max_hit / 2 )
	||   ( IS_AFFECTED(victim, AFF_CHARM) && victim->master
	&&     victim->master->in_room != victim->in_room ) )
	{
	    start_fearing( victim, ch );
	    stop_hunting( victim );
	    do_flee( victim, "" );
	}
    }

    if ( !npcvict
    &&   victim->hit > 0
    &&   victim->hit <= victim->wimpy
    &&   victim->wait == 0 )
	do_flee( victim, "" );
    else
    if ( !npcvict && BV_IS_SET( victim->act, PLR_FLEE ) )
	do_flee( victim, "" );

    tail_chain( ch->game );
    return rNONE;
}

bool is_safe( CHAR_DATA *ch, CHAR_DATA *victim )
{
    if ( !victim || !victim->in_room )
        return FALSE;

    /* Thx Josh! */
    if ( who_fighting( ch ) == ch )
	return FALSE;
                 
    if ( BV_IS_SET( victim->in_room->room_flags, ROOM_SAFE ) )
    {
	set_char_color( AT_MAGIC, ch );
	send_to_char( "You'll have to do that elsewhere.\n", ch );
	return TRUE;
    }

    return FALSE;

}

/* checks is_safe but without the output 
   cuts out imms and safe rooms as well 
   for info only */

/*
 * just verify that a corpse looting is legal
 */
bool legal_loot( CHAR_DATA *ch, CHAR_DATA *victim )
{
  /* pc's can now loot .. why not .. death is pretty final */
  if ( !IS_NPC(ch) )
     return TRUE;
  /* non-charmed mobs can loot anything */
  if ( IS_NPC(ch) && !ch->master )
    return TRUE;
 
  return FALSE;
 }

/*
see if an attack justifies a KILLER flag --- edited so that none do but can't 
murder a no pk person. --- edited again for planetary wanted flags -- well will be soon :p
 */
 
void check_killer( CHAR_DATA *ch, CHAR_DATA *victim )
{
    
    /*
    * Charm-o-rama.
    */
    if ( BV_IS_SET(ch->affected_by, AFF_CHARM) )
    {
        if ( !ch->master )
        {
            std::string buf;

            bug( "Check_killer: %s bad AFF_CHARM",
            IS_NPC(ch) ? ch->short_descr : ch->name );
            affect_strip( ch, gsn_charm_person );
            BV_REMOVE_BIT( ch->affected_by, AFF_CHARM );
            return;
        }

        /* stop_follower( ch ); */
        if ( ch->master )
        check_killer( ch->master, victim );
    }
    
    if ( IS_NPC(victim) )
    {
        if ( !IS_NPC( ch ) )
        {
        for ( size_t x = 0; x < PLANET_MAX; ++x )
        {
            if ( BV_IS_SET(victim->vip_flags , x ) )
            {
                BV_SET_BIT(ch->pcdata->wanted_flags, x );
                ch_printf( ch, "&YYou are now wanted on %s.&w\n", get_flag_name(planet_flags, x, PLANET_MAX) );
            }
        }      
        if ( ch->pcdata->clan )
            ch->pcdata->clan->mkills++;
        ch->pcdata->mkills++;
        gmcp_evt_char_vitals(ch);
        if ( ch->in_room && ch->in_room->area )
            ch->in_room->area->mkills++;
        }
        gmcp_evt_char_status(ch);
	    return;
    }
   
    if ( !IS_NPC(ch) && !IS_NPC(victim) )
    {
        if ( ch->pcdata->clan ) ch->pcdata->clan->pkills++;
            ch->pcdata->pkills++;
        gmcp_evt_char_vitals(ch);
        update_pos(victim);
        if ( victim->pcdata->clan )
            victim->pcdata->clan->pdeaths++;	
        gmcp_evt_char_status(ch);         
    }


    if ( IS_NPC(ch) )
      if ( !IS_NPC(victim) && victim->in_room && victim->in_room->area )
	victim->in_room->area->mdeaths++;

    return;
}



/*
 * Set position of a victim.
 */
void update_pos( CHAR_DATA *victim )
{
    if ( !victim )
    {
      bug( "update_pos: null victim" );
      return;
    }

    if ( victim->hit > 0 )
    {
	if ( victim->position <= POS_STUNNED )
	  victim->position = POS_STANDING;
	if ( IS_AFFECTED( victim, AFF_PARALYSIS ) )
	  victim->position = POS_STUNNED;
	return;
    }

#ifdef NODEATH
    if ( !IS_NPC(victim) && victim->hit <= -500 )
      victim->hit = -250;
#endif

    if ( IS_NPC(victim) || victim->hit <= -500 )
    {
	if ( victim->mount )
	{
	  act( AT_ACTION, "$n falls from $N.",
		victim, NULL, victim->mount, TO_ROOM );
	  BV_REMOVE_BIT( victim->mount->act, ACT_MOUNTED );
	  victim->mount = NULL;
	}
	victim->position = POS_DEAD;
	return;
    }

	 if ( victim->hit <= -400 ) victim->position = POS_MORTAL;
    else if ( victim->hit <= -200 ) victim->position = POS_INCAP;
    else                          victim->position = POS_STUNNED;

    if ( victim->position > POS_STUNNED
    &&   IS_AFFECTED( victim, AFF_PARALYSIS ) )
      victim->position = POS_STUNNED;

    if ( victim->mount )
    {
	act( AT_ACTION, "$n falls unconscious from $N.",
		victim, NULL, victim->mount, TO_ROOM );
	BV_REMOVE_BIT( victim->mount->act, ACT_MOUNTED );
	victim->mount = NULL;
    }
    return;
}


/*
 * Start fights.
 */
void set_fighting( CHAR_DATA *ch, CHAR_DATA *victim )
{
    FIGHT_DATA *fight;

    if ( ch->fighting )
    {
//	    char buf[MAX_STRING_LENGTH];

	    bug( "Set_fighting: %s -> %s (already fighting %s)",
		ch->name, victim->name, ch->fighting->who->name );
//	bug( buf, 0 );
	    return;
    }

    if ( IS_AFFECTED(ch, AFF_SLEEP) )
      affect_strip( ch, gsn_sleep );

    /* Limit attackers -Thoric */
    if ( victim->num_fighting > max_fight(victim) )
    {
	send_to_char( "There are too many people fighting for you to join in.\n", ch );
	return;
    }

    CREATE( fight, FIGHT_DATA, 1 );
    fight->who	 = victim;
    fight->xp	 = (int) xp_compute( ch, victim );
    fight->align = align_compute( ch, victim );
    if ( !IS_NPC(ch) && IS_NPC(victim) )
      fight->timeskilled = times_killed(ch, victim);
    ch->num_fighting = 1;
    ch->fighting = fight;
    ch->position = POS_FIGHTING;
    victim->num_fighting++;
    if ( victim->switched && IS_AFFECTED(victim->switched, AFF_POSSESS) )
    {
	send_to_char( "You are disturbed!\n", victim->switched );
	do_return( victim->switched, "" );
    }
    return;
}


CHAR_DATA *who_fighting( CHAR_DATA *ch )
{
    if ( !ch )
    {
	bug( "who_fighting: null ch" );
	return NULL;
    }
    if ( !ch->fighting )
      return NULL;
    return ch->fighting->who;
}

void free_fight( CHAR_DATA *ch )
{
   if ( !ch )
   {
	bug( "Free_fight: null ch!" );
	return;
   }
   if ( ch->fighting )
   {
     if ( !char_died(ch->fighting->who) )
       --ch->fighting->who->num_fighting;
     DISPOSE( ch->fighting );
   }
   ch->fighting = NULL;
   if ( ch->mount )
     ch->position = POS_MOUNTED;
   else
     ch->position = POS_STANDING;
   /* Berserk wears off after combat. -- Altrag */
   if ( IS_AFFECTED(ch, AFF_BERSERK) )
   {
     affect_strip(ch, gsn_berserk);
     set_char_color(AT_WEAROFF, ch);
     send_to_char(skill_table[gsn_berserk]->msg_off, ch);
     send_to_char("\n", ch);
   }
   return;
}


/*
 * Stop fights.
 */
void stop_fighting( CHAR_DATA *ch, bool fBoth )
{
    CHAR_DATA *fch;

    free_fight( ch );
    update_pos( ch );

    if ( !fBoth )   /* major short cut here by Thoric */
      return;

    for ( fch = first_char; fch; fch = fch->next )
    {
	if ( who_fighting( fch ) == ch )
	{
	    free_fight( fch );
	    update_pos( fch );
	}
    }
    return;
}



void death_cry( CHAR_DATA *ch )
{

    return;
}



void raw_kill( CHAR_DATA *ch, CHAR_DATA *victim )
{
    raw_kill(ch, victim, false);
}

static void raw_kill( CHAR_DATA *ch, CHAR_DATA *victim, bool recycle_gold )
{
    
    CHAR_DATA *victmp;
    
    std::string buf;
    std::string buf2;
    std::string arg;    
    OBJ_DATA *obj, *obj_next;
    SHIP_DATA *ship;
    
    if ( !victim )
    {
      bug( "raw_kill: null victim!" );
      return;
    }
    
    const bool was_defeated = victim->hit <= 0;
    arg = victim->name ? victim->name : "";

    if ( !IS_NPC( victim ) && victim->pcdata && victim->pcdata->clan )
        remove_member( victim );
    if ( ch && !IS_NPC( victim ) && !IS_NPC( ch ) )
    {
      buf = str_printf("%s killed by %s at %d",
          victim->name ? victim->name : "(null)",
          ch->name ? ch->name : "(null)",
          victim->in_room ? victim->in_room->vnum : -1 );
      log_string( buf.c_str() );
      to_channel( buf, CHANNEL_MONITOR, "Monitor", LEVEL_IMMORTAL );
    }

    
    stop_fighting( victim, TRUE );

    if ( ch && !IS_NPC(ch) && !IS_NPC(victim) )
        claim_disintigration( ch , victim );

/* Take care of polymorphed chars */
    if(IS_NPC(victim) && BV_IS_SET(victim->act, ACT_POLYMORPHED))
    {
      ROOM_INDEX_DATA *poly_room = victim->in_room ? victim->in_room : get_room_index( ROOM_VNUM_LIMBO );
      if ( victim->desc && victim->desc->original )
      {
        victmp = victim->desc->original;
        if ( victmp->in_room )
          char_from_room(victmp);
        if ( poly_room )
          char_to_room(victmp, poly_room);
        do_revert(victim, "");
        if ( victmp != victim && !char_died(victmp) )
          raw_kill(ch, victmp);
        return;
      }
      CHAR_DATA *orig = NULL;
      for ( CHAR_DATA *wch = first_char; wch; wch = wch->next )
      {
        if ( wch->switched == victim )
        {
          orig = wch;
          break;
        }
      }
      BV_REMOVE_BIT(victim->act, ACT_POLYMORPHED);
      if ( orig )
      {
        orig->switched = NULL;
        if ( orig->in_room )
          char_from_room(orig);
        if ( poly_room )
          char_to_room(orig, poly_room);
        extract_char(victim, TRUE);
        if ( orig != victim && !char_died(orig) )
          raw_kill(ch, orig);
        return;
      }
    }

const bool escapes = IS_NPC(victim) && BV_IS_SET(victim->act, ACT_NOKILL);
if ( !escapes )
        mprog_death_trigger( ch, victim );
if ( char_died(victim) || (was_defeated && victim->hit > 0) )
      return;

if ( victim->in_room && !escapes )
    rprog_death_trigger( ch && !char_died(ch) ? ch : nullptr, victim );
if ( char_died(victim) || (was_defeated && victim->hit > 0) )
    return;

if ( IS_NPC(victim) && victim->in_room && victim->in_room->area )
{
    AREA_DATA *area = victim->in_room->area;
    if ( recycle_gold && victim->gold > 0 )
    {
        boost_economy(area, victim->gold);
        victim->gold = 0;
    }
    if ( !BV_IS_SET(victim->act, ACT_NOKILL) && victim->vip_flags.any() && area->planet )
    {
        PLANET_DATA *planet = area->planet;
        if ( planet->population > 0 )
            --planet->population;
        planet->pop_support -= 1.0f + 1.0f / (planet->population + 1.0f);
        planet->pop_support = UMAX(-100.0f, planet->pop_support);
    }
}

if ( !IS_NPC(victim) || ( !BV_IS_SET( victim->act, ACT_NOKILL  ) && !BV_IS_SET( victim->act, ACT_NOCORPSE ) ) )
    make_corpse( victim, ch && !char_died(ch) ? ch : nullptr );
else
{
    for ( obj = victim->last_carrying; obj; obj = obj_next )
    {
	obj_next = obj->prev_content;
	obj_from_char( obj );
	extract_obj( obj );
    }
}
    
/*    make_blood( victim ); */

    if ( IS_NPC(victim) )
    {
    	if ( ch && !char_died(ch) && victim->pIndexData && victim->pIndexData->vnum == ch->questmob )
    	{
    	  ch->questmob = -1;
          send_to_char("&RYou have completed your quest! Return to your employer now to gain the reward!\n",ch);
    	  
    	}
	if ( victim->pIndexData )
	  victim->pIndexData->killed++;
	extract_char( victim, TRUE );
	victim = NULL;
	return;
    }

    set_char_color( AT_DIEMSG, victim );
    do_help(victim, "_DIEMSG_" );


/* swreality chnages begin here */


    for ( ship = first_ship; ship; ship = ship->next )
    {
         if ( ship->owner && victim->name && !str_cmp( ship->owner, victim->name ) )
         {
              if ( ship->owner )
                STRFREE( ship->owner );
              ship->owner = STRALLOC( "" );
              if ( ship->pilot )
                STRFREE( ship->pilot );
              ship->pilot = STRALLOC( "" );
              if ( ship->copilot )
                STRFREE( ship->copilot );
              ship->copilot = STRALLOC( "" );
             
              save_ship( ship );
         }
              
    }

    
    if ( victim->plr_home )
    {
      ROOM_INDEX_DATA *room = victim->plr_home;
      
      if ( room->name )
        STRFREE( room->name );
      room->name = STRALLOC( "An Empty Apartment" );

      BV_REMOVE_BIT( room->room_flags , ROOM_PLR_HOME );
      BV_SET_BIT( room->room_flags , ROOM_EMPTY_HOME );
     
      if ( room->area && room->area->filename )
        fold_area( room->area, room->area->filename, FALSE );      
    }

    if ( victim->pcdata && victim->pcdata->clan )
    {
       CLAN_DATA *clan = victim->pcdata->clan;
       if ( clan->leader && victim->name && !str_cmp( victim->name, clan->leader ) )
       {
          STRFREE( clan->leader );
          if ( clan->number1 && clan->number1[0] != '\0' )
          {
             clan->leader = STRALLOC( clan->number1 );
             STRFREE( clan->number1 );
             clan->number1 = STRALLOC( "" );
          }
          else if ( clan->number2 && clan->number2[0] != '\0' )
          {
             clan->leader = STRALLOC( clan->number2 );
             STRFREE( clan->number2 );
             clan->number2 = STRALLOC( "" );
          }
          else
             clan->leader = STRALLOC( "" );
       }
       else if ( clan->number1 && victim->name && !str_cmp( victim->name, clan->number1 ) )
       {
          STRFREE( clan->number1 );
          if ( clan->number2 && clan->number2[0] != '\0' )
          {
             clan->number1 = STRALLOC( clan->number2 );
             STRFREE( clan->number2 );
             clan->number2 = STRALLOC( "" );
          }
          else
             clan->number1 = STRALLOC( "" );
       }
       else if ( clan->number2 && victim->name && !str_cmp( victim->name, clan->number2 ) )
       {
          STRFREE( clan->number2 );
          clan->number2 = STRALLOC( "" );
       }
       
       clan->members = UMAX( 0, clan->members - 1 );
    }

  if ( !victim )
  {
    DESCRIPTOR_DATA *d;
    
    /* Make sure they aren't halfway logged in. */
    for ( d = first_descriptor; d; d = d->next )
      if ( (victim = d->character) && !IS_NPC(victim)  )
        break;
    if ( d )
      close_socket( d, TRUE );
  }
  else        
  {
    quitting_char = victim;
    save_char_obj( victim );
    saving_char = NULL;
    extract_char( victim, TRUE );
    victim = NULL;
  }

  if ( !arg.empty() )
  {
    buf = str_printf("%s%c/%s", PLAYER_DIR, tolower((unsigned char)arg[0]),
            capitalize( arg ).c_str() );
    buf2 = str_printf("%s%c/%s", BACKUP_DIR, tolower((unsigned char)arg[0]),
            capitalize( arg ).c_str() );
    
    rename( buf.c_str(), buf2.c_str() );
    
    buf = str_printf("%s%c/%s.clone", PLAYER_DIR, tolower((unsigned char)arg[0]),
            capitalize( arg ).c_str() );
    buf2 = str_printf("%s%c/%s", PLAYER_DIR, tolower((unsigned char)arg[0]),
            capitalize( arg ).c_str() );

    rename( buf.c_str(), buf2.c_str() );

    buf = str_printf("%s%s", GOD_DIR, capitalize(arg).c_str() );  
   
    if ( !remove( buf.c_str() ) )
    {
      if ( ch && !char_died(ch) )
        send_to_char( "Player's immortal data destroyed.\n", ch );
    }
    else if ( errno != ENOENT )
    {
      if ( ch && !char_died(ch) )
        ch_printf( ch, "Unknown error #%d - %s (immortal data).  Report to Thoric\n",
                errno, strerror( errno ) );
      std::string tmp = str_printf("%s slaying %s",
          (ch && !char_died(ch) && ch->name) ? ch->name : "(null)", buf.c_str() );
      perror( tmp.c_str() );
    }

    buf = str_printf("%s%c/%s.home", PLAYER_DIR, tolower((unsigned char)arg[0]),
          capitalize( arg ).c_str() );
    remove( buf.c_str() );
  }
  
  return;


/* original player kill started here
    
    extract_char( victim, FALSE );
    if ( !victim )
    {
      bug( "oops! raw_kill: extract_char destroyed pc char" );
      return;
    }
    while ( victim->first_affect )
	affect_remove( victim, victim->first_affect );
    victim->resistant   = 0;
    victim->susceptible = 0;
    victim->immune      = 0;
    victim->carry_weight= 0;
    victim->armor	= 100;
    victim->mod_str	= 0;
    victim->mod_dex	= 0;
    victim->mod_wis	= 0;
    victim->mod_int	= 0;
    victim->mod_con	= 0;
    victim->mod_cha	= 0;
    victim->mod_lck   	= 0;
    victim->damroll	= 0;
    victim->hitroll	= 0;
    victim->mental_state = -10;
    victim->alignment	= URANGE( -1000, victim->alignment, 1000 );
    victim->saving_spell_staff = 0;
    victim->position	= POS_RESTING;
    victim->hit		= UMAX( 1, victim->hit  );
    victim->mana	= UMAX( 1, victim->mana );
    victim->move	= UMAX( 1, victim->move );
    
    victim->pcdata->condition[COND_FULL]   = 12;
    victim->pcdata->condition[COND_THIRST] = 12;
    
    if ( BV_IS_SET( ch->game->get_sysdata()->save_flags, SV_DEATH ) )
	save_char_obj( victim );
    return;

*/

}



void group_gain( CHAR_DATA *ch, CHAR_DATA *victim )
{
    std::string buf;
    ROOM_INDEX_DATA *room;
    CHAR_DATA *gch;
    CHAR_DATA *gch_next;
    CHAR_DATA *lch;
    int xp;
    int members;

    /*
     * Monsters don't get kill xp's or alignment changes.
     * Dying of mortal wounds or poison doesn't give xp to anyone!
     */
    if ( !ch || IS_NPC(ch) || victim == ch || !ch->in_room )
	return;

    room = ch->in_room;
    members = 0;
    
    for ( gch = room->first_person; gch; gch = gch->next_in_room )
    {
	if ( is_same_group( gch, ch ) )
	    members++;
    }

    if ( members == 0 )
    {
	bug( "Group_gain: members (%d).", members );
	members = 1;
    }

    lch = ch->leader ? ch->leader : ch;

    for ( gch = room->first_person; gch; gch = gch_next )
    {
	OBJ_DATA *obj;
	OBJ_DATA *obj_next;

	gch_next = gch->next_in_room;

	if ( !is_same_group( gch, ch ) )
	    continue;

	xp = (int) (xp_compute( gch, victim ) / members);
	 
	gch->alignment = align_compute( gch, victim );
	
	if ( !IS_NPC(gch) && IS_NPC(victim) && gch->pcdata && gch->pcdata->clan
	&& victim->mob_clan && victim->mob_clan[0] != '\0'
	&& !str_cmp ( gch->pcdata->clan->name , victim->mob_clan ) )
	{
	     xp = 0;
	     buf = "You receive no experience for killing your organizations resources.\n";
	     send_to_char( buf, gch );
	}
	else
	{
	   buf = str_printf("You receive %d combat experience.\n", xp );
	   send_to_char( buf, gch );
	}
        
        gain_exp( gch, xp , COMBAT_ABILITY );
        
        if ( lch == gch && members > 1 )
        {
           xp = URANGE( members, xp*members, (exp_level( gch->skill_level[LEADERSHIP_ABILITY]+1) - exp_level(gch->skill_level[LEADERSHIP_ABILITY] )/10) );  
           buf = str_printf("You get %d leadership experience for leading your group to victory.\n", xp ); 
	   send_to_char( buf, gch );
           gain_exp( gch, xp , LEADERSHIP_ABILITY );
        }   
        
        
	for ( obj = gch->first_carrying; obj; obj = obj_next )
	{
	    obj_next = obj->next_content;
	    if ( obj->wear_loc == WEAR_NONE )
		continue;

	    if ( ( IS_OBJ_STAT(obj, ITEM_ANTI_EVIL)    && IS_EVIL(gch)    )
	    ||   ( IS_OBJ_STAT(obj, ITEM_ANTI_GOOD)    && IS_GOOD(gch)    )
	    ||   ( IS_OBJ_STAT(obj, ITEM_ANTI_NEUTRAL) && IS_NEUTRAL(gch) ) )
	    {
		act( AT_MAGIC, "You are zapped by $p.", gch, obj, NULL, TO_CHAR );
		act( AT_MAGIC, "$n is zapped by $p.",   gch, obj, NULL, TO_ROOM );
	        
		obj_from_char( obj );
		if ( gch->in_room )
		{
		    obj = obj_to_room( obj, gch->in_room );
		    if ( obj && !obj_extracted(obj) )
			oprog_zap_trigger(gch, obj);  /* mudprogs */
		}
		else
		{
		    extract_obj( obj );
		}
		if ( char_died(gch) || !gch->in_room )
		  break;
	    }
	}
	if ( gch_next && ( char_died(gch_next) || gch_next->in_room != room ) )
	    break;
    }

    return;
}


int align_compute( CHAR_DATA *gch, CHAR_DATA *victim )
{

/* never cared much for this system

    int align, newalign;

    align = gch->alignment - victim->alignment;

    if ( align >  500 )
	newalign  = UMIN( gch->alignment + (align-500)/4,  1000 );
    else
    if ( align < -500 )
	newalign  = UMAX( gch->alignment + (align+500)/4, -1000 );
    else
	newalign  = gch->alignment - (int) (gch->alignment / 4);
    
    return newalign;

make it simple instead */

    return URANGE ( -1000, 
                     (int) ( gch->alignment - victim->alignment/5 ),
                     1000 );

}


/*
 * Calculate how much XP gch should gain for killing victim
 * Lots of redesigning for new exp system by Thoric
 */
int xp_compute( CHAR_DATA *gch, CHAR_DATA *victim )
{
    int align;
    int xp;

    xp	  = (get_exp_worth( victim )
    	  *  URANGE( 1, (victim->skill_level[COMBAT_ABILITY] - gch->skill_level[COMBAT_ABILITY]) + 10, 20 )) / 10;
    align = gch->alignment - victim->alignment;

    /* bonus for attacking opposite alignment */
    if ( align >  990 || align < -990 )
	xp = (xp*5) >> 2;
    else
    /* penalty for good attacking same alignment */
    if ( gch->alignment > 300 && align < 250 )
	xp = (xp*3) >> 2;

    xp = number_range( (xp*3) >> 2, (xp*5) >> 2 );

    /* reduce exp for killing the same mob repeatedly		-Thoric */
    if ( !IS_NPC( gch ) && IS_NPC( victim ) )
    {
	int times = times_killed( gch, victim );

	if ( times >= 5 )
	   xp = 0;
	else
	if ( times )
	   xp = (xp * (5-times)) / 5;
    }

    /* new xp cap for swreality */
    
    return URANGE(1, xp, ( exp_level(  gch->skill_level[COMBAT_ABILITY]+1 ) - exp_level( gch->skill_level[COMBAT_ABILITY]) )   );
}


/*
 * Revamped by Thoric to be more realistic
 */
void dam_message( CHAR_DATA *ch, CHAR_DATA *victim, int dam, int dt )
{
    std::string buf1, buf2, buf3;
    const char *vs;
    const char *vp;
    const char *attack;
    char punct;
    int dampc;
    struct skill_type *skill = NULL;
    bool gcflag = FALSE;
    bool gvflag = FALSE;

    if ( ! dam )
      dampc = 0;
    else
    {
      int max_hit = UMAX( 1, victim->max_hit );
      dampc = ( (dam * 1000) / max_hit) +
              ( 50 - ((victim->hit * 50) / max_hit) );
    }

   /*		     10 * percent					*/
	 if ( dam ==      0 ) { vs = "miss";	vp = "misses";		}
    else if ( dampc <=    5 ) { vs = "barely scratch";vp = "barely scratches";}
    else if ( dampc <=   10 ) { vs = "scratch";	vp = "scratches";	}
    else if ( dampc <=   20 ) { vs = "nick";	vp = "nicks";		}
    else if ( dampc <=   30 ) { vs = "graze";	vp = "grazes";		}
    else if ( dampc <=   40 ) { vs = "bruise";	vp = "bruises";		}
    else if ( dampc <=   50 ) { vs = "hit";	vp = "hits";		}
    else if ( dampc <=   60 ) { vs = "injure";	vp = "injures";		}
    else if ( dampc <=   75 ) { vs = "thrash";	vp = "thrashes";	}
    else if ( dampc <=   80 ) { vs = "wound";	vp = "wounds";		}
    else if ( dampc <=   90 ) { vs = "maul";    vp = "mauls";		}
    else if ( dampc <=  125 ) { vs = "decimate";vp = "decimates";	}
    else if ( dampc <=  150 ) { vs = "devastate";vp = "devastates";	}
    else if ( dampc <=  200 ) { vs = "maim";	vp = "maims";		}
    else if ( dampc <=  300 ) { vs = "MUTILATE";vp = "MUTILATES";	}
    else if ( dampc <=  400 ) { vs = "DISEMBOWEL";vp = "DISEMBOWELS";	}
    else if ( dampc <=  500 ) { vs = "MASSACRE";  vp = "MASSACRES";	}
    else if ( dampc <=  600 ) { vs = "PULVERIZE"; vp = "PULVERIZES";	}
    else if ( dampc <=  750 ) { vs = "EVISCERATE";vp = "EVISCERATES";	}
    else if ( dampc <=  990 ) { vs = "* OBLITERATE *";
			        vp = "* OBLITERATES *";			}
    else                      { vs = "*** ANNIHILATE ***";
			        vp = "*** ANNIHILATES ***";		}

    punct   = (dampc <= 30) ? '.' : '!';

    if ( dam == 0 && (!IS_NPC(ch) && 
       (BV_IS_SET(ch->pcdata->flags, PCFLAG_GAG)))) gcflag = TRUE;

    if ( dam == 0 && (!IS_NPC(victim) &&
       (BV_IS_SET(victim->pcdata->flags, PCFLAG_GAG)))) gvflag = TRUE;

    if ( dt >=0 && dt < top_sn )
	skill = skill_table[dt];
	
    if ( dt == (TYPE_HIT + WEAPON_BLASTER ) )	
    {    
         char sound[MAX_STRING_LENGTH];
         int vol = number_range( 20 , 80 );
         
         SPRINTF( sound , "!!SOUND(blaster V=%d)" , vol );
         sound_to_room(ch->in_room, sound);
    }
    
    if ( dt == TYPE_HIT || dam==0 )
    {
	buf1 = str_printf("$n %s $N%c",  vp, punct );
	buf2 = str_printf("You %s $N%c", vs, punct );
	buf3 = str_printf("$n %s you%c", vp, punct );
    }
    else
    if ( dt > TYPE_HIT && is_wielding_poisoned( ch ) )
    {
        attack = flag_bit_name((dt - TYPE_HIT), obj_attack_table);
        if (attack == nullptr )
    	{
            bug( "Dam_message: bad dt %d.", dt );
            dt  = TYPE_HIT;
            attack = flag_bit_name((WEAPON_FIRST), obj_attack_table);
        }

	buf1 = str_printf("$n's poisoned %s %s $N%c", attack, vp, punct );
	buf2 = str_printf("Your poisoned %s %s $N%c", attack, vp, punct );
	buf3 = str_printf("$n's poisoned %s %s you%c", attack, vp, punct ); 
    }
    else
    {
	if ( skill )
	{
	    attack	= skill->noun_damage;
	    if ( dam == 0 )
	    {
		bool found = FALSE;

		if ( skill->miss_char && skill->miss_char[0] != '\0' )
		{
		   act( AT_HIT, skill->miss_char, ch, NULL, victim, TO_CHAR );
		   found = TRUE;
		}
		if ( skill->miss_vict && skill->miss_vict[0] != '\0' )
		{
		   act( AT_HITME, skill->miss_vict, ch, NULL, victim, TO_VICT );
		   found = TRUE;
		}
		if ( skill->miss_room && skill->miss_room[0] != '\0' )
		{
		   act( AT_ACTION, skill->miss_room, ch, NULL, victim, TO_NOTVICT );
		   found = TRUE;
		}
		if ( found )	/* miss message already sent */
		  return;
	    }
	    else
	    {
		if ( skill->hit_char && skill->hit_char[0] != '\0' )
		  act( AT_HIT, skill->hit_char, ch, NULL, victim, TO_CHAR );
		if ( skill->hit_vict && skill->hit_vict[0] != '\0' )
		  act( AT_HITME, skill->hit_vict, ch, NULL, victim, TO_VICT );
		if ( skill->hit_room && skill->hit_room[0] != '\0' )
		  act( AT_ACTION, skill->hit_room, ch, NULL, victim, TO_NOTVICT );
	    }
	}
    else
    {
        attack = flag_bit_name((dt - TYPE_HIT), obj_attack_table);
        if (attack == nullptr )
    	{
            bug( "Dam_message: bad dt %d.", dt );
            dt  = TYPE_HIT;
            attack = flag_bit_name((WEAPON_FIRST), obj_attack_table);
        }
    }

	buf1 = str_printf("$n's %s %s $N%c",  attack, vp, punct );
	buf2 = str_printf("Your %s %s $N%c",  attack, vp, punct );
	buf3 = str_printf("$n's %s %s you%c", attack, vp, punct );
    }

    if ( ch->skill_level[COMBAT_ABILITY] >= 50 )
    {
        std::string tmp = buf2;   // copy old content        
        buf2 = str_printf("%s You do %d points of damage.", tmp.c_str(), dam);

    }
    act( AT_ACTION, buf1, ch, NULL, victim, TO_NOTVICT );
    if (!gcflag)  act( AT_HIT, buf2, ch, NULL, victim, TO_CHAR );
    if (!gvflag) act( AT_HITME, buf3, ch, NULL, victim, TO_VICT );

    return;
}


void do_kill( CHAR_DATA *ch, char *argument )
{
    std::string arg;
    CHAR_DATA *victim;

    one_argument( argument, arg );

    if ( arg.empty() )
    {
	send_to_char( "Kill whom?\n", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "They aren't here.\n", ch );
	return;
    }

    if ( !IS_NPC(victim) )
    {
	    send_to_char( "You must MURDER a player.\n", ch );
	    return;
    }

   /*
    *
    else
    {
	if ( IS_AFFECTED(victim, AFF_CHARM) && victim->master != NULL )
	{
	    send_to_char( "You must MURDER a charmed creature.\n", ch );
	    return;
	}
    }
    *
    */

    if ( victim == ch )
    {
	send_to_char( "You hit yourself.  Ouch!\n", ch );
	multi_hit( ch, ch, TYPE_UNDEFINED );
	return;
    }

    if ( is_safe( ch, victim ) )
	return;

    if ( IS_AFFECTED(ch, AFF_CHARM) && ch->master == victim )
    {
    act( AT_PLAIN, "$N is your beloved master.", ch, NULL, victim, TO_CHAR );
	return;
    }

    if ( ch->position == POS_FIGHTING )
    {
	send_to_char( "You do the best you can!\n", ch );
	return;
    }

    if ( victim->vip_flags.any() && !BV_IS_SET( victim->act, ACT_DROID )  )
       ch->alignment -= 10;

    WAIT_STATE( ch, 1 * PULSE_VIOLENCE );
    multi_hit( ch, victim, TYPE_UNDEFINED );
    return;
}



void do_murde( CHAR_DATA *ch, char *argument )
{
    send_to_char( "If you want to MURDER, spell it out.\n", ch );
    return;
}



void do_murder( CHAR_DATA *ch, char *argument )
{
    std::string arg;
    CHAR_DATA *victim;
//  char  logbuf[MAX_STRING_LENGTH];

    if ( !ch->in_room )
        return;

    one_argument( argument, arg );

    if ( arg.empty() )
    {
	send_to_char( "Murder whom?\n", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "They aren't here.\n", ch );
	return;
    }

    if ( victim == ch )
    {
	send_to_char( "Suicide is a mortal sin.\n", ch );
	return;
    }

    if ( !BV_IS_SET(ch->in_room->room_flags, ROOM_ARENA))
    {
      log_printf( "%s: murder %s" , ch->name, arg.c_str() );
    }

    if ( !IS_NPC(victim) && BV_IS_SET(victim->act, PLR_AFK))
    {
      log_printf( "%s just attacked %s with an afk flag on!." , ch->name, victim->name );
    }

    if ( is_safe( ch, victim ) )
       return;
        
    if ( IS_AFFECTED(ch, AFF_CHARM) ) 
    {
      if ( ch->master == victim )
      {
        act( AT_PLAIN, "$N is your beloved master.", ch, NULL, victim, TO_CHAR );
	return;
      }
    }

    if ( ch->position == POS_FIGHTING )
    {
	send_to_char( "You do the best you can!\n", ch );
	return;
    }

    if ( !IS_NPC( victim ) && BV_IS_SET( ch->act, PLR_NICE ) )
    {
      send_to_char( "You feel too nice to do that!\n", ch );
      return;
    }

    if ( !BV_IS_SET( victim->act, ACT_DROID )  )
        ch->alignment = URANGE( -1000, ch->alignment - 10, 1000 );
    
    WAIT_STATE( ch, 1 * PULSE_VIOLENCE );
    multi_hit( ch, victim, TYPE_UNDEFINED );
    return;
}

bool in_arena( CHAR_DATA *ch )
{
if ( !ch || !ch->in_room )
  return FALSE;

if ( ch->in_room->area && ch->in_room->area->filename
&&   !str_cmp( ch->in_room->area->filename, "arena.are" ) )
  return TRUE;

if ( ch->in_room->vnum < 29 || ch->in_room->vnum > 43 )
  return FALSE;

return TRUE;
}


void do_flee( CHAR_DATA *ch, char *argument )
{
    ROOM_INDEX_DATA *was_in;
    ROOM_INDEX_DATA *now_in;
    int attempt;
    sh_int door;
    EXIT_DATA *pexit;

    if ( !ch->in_room )
        return;

    if ( !who_fighting( ch ) )
    {
	if ( ch->position == POS_FIGHTING )
	{
	  if ( ch->mount )
	    ch->position = POS_MOUNTED;
	  else
	    ch->position = POS_STANDING;
	}
	send_to_char( "You aren't fighting anyone.\n", ch );
	return;
    }

    if ( ch->move <= 0 )
    {
	send_to_char( "You're too exhausted to flee from combat!\n", ch );
	return;
    }

    /* No fleeing while stunned. - Narn */
    if ( ch->position < POS_FIGHTING )
	return; 

    was_in = ch->in_room;
    for ( attempt = 0; attempt < 8; attempt++ )
    {

	door = number_door( );
	if ( ( pexit = get_exit(was_in, door) ) == NULL
	||   !pexit->to_room
	|| ( IS_SET(pexit->exit_info, EX_CLOSED)
	&&   !IS_AFFECTED( ch, AFF_PASS_DOOR ) )
	|| ( IS_NPC(ch)
	&&   BV_IS_SET(pexit->to_room->room_flags, ROOM_NO_MOB) ) )
	    continue;
 
      if ( !permsneak(ch) )
      {
	affect_strip ( ch, gsn_sneak );
        BV_REMOVE_BIT   ( ch->affected_by, AFF_SNEAK );
      }
	if ( ch->mount && ch->mount->fighting )
	    stop_fighting( ch->mount, TRUE );
	move_char( ch, pexit, 0 );
	if ( char_died(ch) )
	    return;

	if ( ( now_in = ch->in_room ) == NULL )
	    return;
	if ( now_in == was_in )
	    continue;

	for ( CHAR_DATA *rch = was_in->first_person, *rch_next = NULL; rch; rch = rch_next )
	{
	    rch_next = rch->next_in_room;
	    if ( IS_AWAKE(rch) && can_see(rch, ch) )
		act( AT_FLEE, "$N runs for cover!", rch, NULL, ch, TO_CHAR );
	}
	if ( char_died(ch) )
	    return;

	act( AT_FLEE, "$n glances around for signs of pursuit.", ch, NULL, NULL, TO_ROOM );
        send_to_char( "You run for cover!\n", ch );
    
	stop_fighting( ch, TRUE );
	return;
    }

    send_to_char( "You attempt to run for cover!\n", ch );
    return;
}

bool get_cover( CHAR_DATA *ch )
{
    ROOM_INDEX_DATA *was_in;
    ROOM_INDEX_DATA *now_in;
    int attempt;
    sh_int door;
    EXIT_DATA *pexit;

    if ( !ch || !ch->in_room )
	return FALSE;

    if ( !who_fighting( ch ) )
	return FALSE;

    if ( ch->position < POS_FIGHTING )
	return FALSE; 

    was_in = ch->in_room;
    for ( attempt = 0; attempt < 10; attempt++ )
    {

	door = number_door( );
	if ( ( pexit = get_exit(was_in, door) ) == NULL
	||   !pexit->to_room
	|| ( IS_SET(pexit->exit_info, EX_CLOSED)
	&&   !IS_AFFECTED( ch, AFF_PASS_DOOR ) )
	|| ( IS_NPC(ch)
	&&   BV_IS_SET(pexit->to_room->room_flags, ROOM_NO_MOB) ) )
	    continue;
 
        affect_strip ( ch, gsn_sneak );
        BV_REMOVE_BIT   ( ch->affected_by, AFF_SNEAK );
	if ( ch->mount && ch->mount->fighting )
	    stop_fighting( ch->mount, TRUE );
	move_char( ch, pexit, 0 );
	if ( char_died(ch) )
	    return FALSE;
	if ( ( now_in = ch->in_room ) == NULL )
	    return FALSE;
	if ( now_in == was_in )
	    continue;

	for ( CHAR_DATA *rch = was_in->first_person, *rch_next = NULL; rch; rch = rch_next )
	{
	    rch_next = rch->next_in_room;
	    if ( IS_AWAKE(rch) && can_see(rch, ch) )
		act( AT_FLEE, "$N sprints for cover!", rch, NULL, ch, TO_CHAR );
	}
	if ( char_died(ch) )
	    return FALSE;

	act( AT_FLEE, "$n spins around and takes aim.", ch, NULL, NULL, TO_ROOM );

	stop_fighting( ch, TRUE );

	return TRUE;
    }

    return FALSE;
}



void do_sla( CHAR_DATA *ch, char *argument )
{
    send_to_char( "If you want to SLAY, spell it out.\n", ch );
    return;
}



void do_slay( CHAR_DATA *ch, char *argument )
{
    CHAR_DATA *victim;
    std::string arg;
    std::string arg2;
    std::string argstr = argument;

    argstr = one_argument( argstr, arg );
    one_argument( argstr, arg2 );
    if ( arg.empty() )
    {
	send_to_char( "Slay whom?\n", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "They aren't here.\n", ch );
	return;
    }

    if ( ch == victim )
    {
	send_to_char( "Suicide is a mortal sin.\n", ch );
	return;
    }

    if ( !IS_NPC(victim) 
    && ( get_trust( victim ) == 103 || get_trust( ch ) < 103) )
    {
	send_to_char( "You failed.\n", ch );
	return;
    }

    if ( !str_cmp( arg2, "immolate" ) )
    {
      act( AT_FIRE, "Your fireball turns $N into a blazing inferno.",  ch, NULL, victim, TO_CHAR    );
      act( AT_FIRE, "$n releases a searing fireball in your direction.", ch, NULL, victim, TO_VICT    );
      act( AT_FIRE, "$n points at $N, who bursts into a flaming inferno.",  ch, NULL, victim, TO_NOTVICT );
    }

    else if ( !str_cmp( arg2, "shatter" ) )
    {
      act( AT_LBLUE, "You freeze $N with a glance and shatter the frozen corpse into tiny shards.",  ch, NULL, victim, TO_CHAR    );
      act( AT_LBLUE, "$n freezes you with a glance and shatters your frozen body into tiny shards.", ch, NULL, victim, TO_VICT    );
      act( AT_LBLUE, "$n freezes $N with a glance and shatters the frozen body into tiny shards.",  ch, NULL, victim, TO_NOTVICT );
    }

    else if ( !str_cmp( arg2, "demon" ) )
    {
      act( AT_IMMORT, "You gesture, and a slavering demon appears.  With a horrible grin, the",  ch, NULL, victim, TO_CHAR );
      act( AT_IMMORT, "foul creature turns on $N, who screams in panic before being eaten alive.",  ch, NULL, victim, TO_CHAR );
      act( AT_IMMORT, "$n gestures, and a slavering demon appears.  The foul creature turns on",  ch, NULL, victim, TO_VICT );
      act( AT_IMMORT, "you with a horrible grin.   You scream in panic before being eaten alive.",  ch, NULL, victim, TO_VICT );
      act( AT_IMMORT, "$n gestures, and a slavering demon appears.  With a horrible grin, the",  ch, NULL, victim, TO_NOTVICT );
      act( AT_IMMORT, "foul creature turns on $N, who screams in panic before being eaten alive.",  ch, NULL, victim, TO_NOTVICT );
    }

    else if ( !str_cmp( arg2, "pounce" ) )
    {
      act( AT_BLOOD, "Leaping upon $N with bared fangs, you tear open $S throat and toss the corpse to the ground...",  ch, NULL, victim, TO_CHAR );
      act( AT_BLOOD, "In a heartbeat, $n rips $s fangs through your throat!  Your blood sprays and pours to the ground as your life ends...", ch, NULL, victim, TO_VICT );
      act( AT_BLOOD, "Leaping suddenly, $n sinks $s fangs into $N's throat.  As blood sprays and gushes to the ground, $n tosses $N's dying body away.",  ch, NULL, victim, TO_NOTVICT );
    }
 
    else if ( !str_cmp( arg2, "slit" ) )
    {
      act( AT_BLOOD, "You calmly slit $N's throat.", ch, NULL, victim, TO_CHAR );
      act( AT_BLOOD, "$n reaches out with a clawed finger and calmly slits your throat.", ch, NULL, victim, TO_VICT );
      act( AT_BLOOD, "$n calmly slits $N's throat.", ch, NULL, victim, TO_NOTVICT );
    }

    else if (!str_cmp(arg2, "bslap") && get_trust(ch) >= LEVEL_ASCENDANT) {
      act(AT_LBLUE, "You raise your hand and lay a mighty bitchslap on $N, knocking their head clean off.", ch, NULL, victim, TO_CHAR);
      act(AT_LBLUE, "$n raises $s hand and lays a mighty bitchslap on you, knocking your head clean off.", ch, NULL, victim, TO_VICT);
      act(AT_LBLUE, "$n raises $s hand and lays a mighty bitchslap on $N, knocking $S head clean off.", ch, NULL, victim, TO_NOTVICT);
    }
      
    else
    {
      act( AT_IMMORT, "You slay $N in cold blood!",  ch, NULL, victim, TO_CHAR    );
      act( AT_IMMORT, "$n slays you in cold blood!", ch, NULL, victim, TO_VICT    );
      act( AT_IMMORT, "$n slays $N in cold blood!",  ch, NULL, victim, TO_NOTVICT );
    }

    set_cur_char(victim);
    raw_kill( ch, victim );
    return;
}
