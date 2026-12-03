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
* Comments: 'notes' attached to players to keep track of outstanding       * 
*           and problem players.  -haus 6/25/1995                          * 
****************************************************************************/

/*  INSTALLATION: 1) Add following stuff to mud.h
 *
 *  NOTE_DATA *      comments;   (* inside char_data definition *)
 *  DECLARE_DO_FUN( do_comment      );
 *
 *                2) Add do_comment to interp.c, as usual
 *
 *                3) in save.c the following must be added
 *
 * save.c:107:     if ( ch->pcdata->comments )                                              (* saves comments *)
 * save.c:108:       fwrite_comments( ch, fp );                                           (*  in file *)
 *
 *
 * save.c:411:    ch->pcdata->comments                        = NULL;                   (* nulls ch->pcdata->comments *)
 *
 *
 * save.c:457:         else if ( !str_cmp( word, "COMMENT") ) fread_comment(ch, fp ); (*snags #COMMENT*)
 *
 *                4) That looks like it to these eyes.  Lemme know if i forgot anything.
 *
 *
 * EXAMPLE:  See end of this file.
 *
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "mud.h"

void note_attach(CHAR_DATA *ch);
bool check_parse_name( const std::string& name );

static void release_comment_target( CHAR_DATA *victim, DESCRIPTOR_DATA *offline_desc )
{
    if ( !offline_desc )
        return;

    if ( victim )
    {
        if ( victim->pcdata && victim->pcdata->pet )
        {
            CHAR_DATA *pet = victim->pcdata->pet;
            victim->pcdata->pet = NULL;
            pet->master = NULL;
            pet->leader = NULL;
            extract_char( pet, TRUE );
        }
        victim->desc = NULL;
        free_char( victim );
    }
    offline_desc->character = NULL;
    DISPOSE_ARRAY( offline_desc->outbuf );
    DISPOSE( offline_desc );
}

static CHAR_DATA *find_comment_target( CHAR_DATA *ch, const std::string& name, DESCRIPTOR_DATA **offline_desc )
{
    CHAR_DATA *victim;
    DESCRIPTOR_DATA *d;
    struct stat fst;
    std::string fname;

    *offline_desc = NULL;

    if ( name.empty() )
        return NULL;

    for ( victim = resolve_game_context(ch ? ch->game : nullptr)->first_char; victim; victim = victim->next )
    {
        if ( !IS_NPC( victim ) && victim->name && !str_cmp( victim->name, name ) )
            return victim;
    }

    victim = get_char_world( ch, name );
    if ( victim )
        return victim;

    std::string cap_name = name;
    cap_name[0] = UPPER( static_cast<unsigned char>( cap_name[0] ) );
    if ( !check_parse_name( cap_name ) )
        return NULL;

    fname = str_printf( "%s%c/%s", PLAYER_DIR, tolower( static_cast<unsigned char>( cap_name[0] ) ),
                        capitalize( cap_name ).c_str() );
    if ( stat( fname.c_str(), &fst ) == -1 )
        return NULL;

    CREATE( d, DESCRIPTOR_DATA, 1 );
    d->game = ch->game;
    d->next = NULL;
    d->prev = NULL;
    d->connected = CON_GET_NAME;
    d->outsize = 2000;
    CREATE_ARRAY( d->outbuf, char, d->outsize );

    if ( !load_char_obj( d, cap_name, FALSE ) || !d->character )
    {
        release_comment_target( d->character, d );
        return NULL;
    }

    *offline_desc = d;
    return d->character;
}

void comment_remove( CHAR_DATA *ch, CHAR_DATA *victim, NOTE_DATA *pnote )
{
    bool found = false;

    (void)ch;

    if ( !victim || IS_NPC( victim ) || !victim->pcdata )
    {
      bug( "comment remove: NPC" );
      return;
    }
    if ( !victim->pcdata->comments )
    {
      bug( "comment remove: null board" );
      return;
    }

    if ( !pnote )
    {
      bug( "comment remove: null pnote" );
      return;
    }

    for ( NOTE_DATA *cur = victim->pcdata->comments; cur; cur = cur->next )
    {
      if ( cur == pnote )
      {
        found = true;
        break;
      }
    }
    if ( !found )
    {
      bug( "comment remove: pnote not in victim->pcdata->comments" );
      return;
    }

    /*
     * Remove comment from linked list.
     */
    if ( !pnote->prev )
      victim->pcdata->comments = pnote->next;
    else
      pnote->prev->next = pnote->next;

    if ( pnote->next )
      pnote->next->prev = pnote->prev;

    if ( pnote->text )        STRFREE( pnote->text    );
    if ( pnote->subject )     STRFREE( pnote->subject );
    if ( pnote->to_list )     STRFREE( pnote->to_list );
    if ( pnote->date )        STRFREE( pnote->date    );
    if ( pnote->sender )      STRFREE( pnote->sender  );
    if ( pnote->yesvotes )    STR_DISPOSE( pnote->yesvotes );
    if ( pnote->novotes )     STR_DISPOSE( pnote->novotes );
    if ( pnote->abstentions ) STR_DISPOSE( pnote->abstentions );
    DISPOSE( pnote );

    /*
     * Rewrite entire list.
     */
     save_char_obj(victim);

    return;
}

void do_comment( CHAR_DATA *ch, char *argument )
{
//  char buf[MAX_STRING_LENGTH];
    std::string	arg;
    std::string arg1;
	std::string argstr = argument ? argument : "";
    NOTE_DATA  *pnote;
    CHAR_DATA  *victim;
    DESCRIPTOR_DATA *offline_desc = NULL;
    int vnum;
    int anum;

    if ( !ch )
        return;

    if ( IS_NPC(ch) || !ch->pcdata )
    {
	send_to_char("Mobs can't use the comment command.\n", ch);
	return;
    }

    if ( !ch->desc || ch->desc->closing || ch->desc->write_failed )
    {
	bug( "do_comment: no descriptor" );
	return;
    }

    /* Put in to prevent crashing when someone issues a comment command
       from within the editor. -Narn */
    if ( ch->desc->connected == CON_EDITING )
    {
	send_to_char("You can't use the comment command from within the editor.\n", ch);
	return;
    }

    switch( ch->substate )
    {
	default:
	  break;
	case SUB_WRITING_NOTE:

	  if ( !ch->pcdata->pnote )
	  {
	     bug( "do_comment: note got lost?" );
	     send_to_char( "Your note got lost!\n", ch );
	     stop_editing(ch);
	     return;
	  }
          if ( !argstr.empty() || ch->dest_buf != ch->pcdata->pnote || !ch->editor )
          {
              bug( "do_comment: SUB_WRITING_NOTE mismatch." );
              stop_editing( ch );
              return;
          }
	  if ( ch->pcdata->pnote->text )
	     STRFREE( ch->pcdata->pnote->text );
	  ch->pcdata->pnote->text = copy_buffer( ch );
	  stop_editing( ch );	   
	  return;
    }

    CHECK_SUBRESTRICTED( ch );
    set_char_color( AT_NOTE, ch );
    argstr = one_argument( argstr, arg );
    smash_tilde( argstr );

    if ( !str_cmp( arg, "list" ) )
    {
        victim = find_comment_target( ch, argstr, &offline_desc );
	if (!victim)
	{
	   send_to_char("No such player.\n", ch);
	   return;
	}

        if ( IS_NPC(victim) || !victim->pcdata )
        {
	    send_to_char("No comments about mobs\n", ch);
	    release_comment_target( victim, offline_desc );
	    return;
        }

	if ( get_trust(victim) >= get_trust( ch ) )
	{
	  send_to_char( "You're not of the right caliber to do this...\n", ch );
	  release_comment_target( victim, offline_desc );
	  return;
	}

	if ( !victim->pcdata->comments )
	{
	  send_to_char( "There are no relevant comments.\n", ch );
	  release_comment_target( victim, offline_desc );
	  return;
	}

	vnum = 0;
	for ( pnote = victim->pcdata->comments; pnote; pnote = pnote->next )
	{
	  vnum++;
	  ch_printf( ch, "%2d) %-10s [%s] %s\n",
	     vnum,
	     pnote->sender,
             pnote->date, 
	     pnote->subject );
/* Brittany added date to comment list and whois with above change */
	}

	/* act( AT_ACTION, "$n glances over the notes.", ch, NULL, NULL, TO_ROOM ); */
	release_comment_target( victim, offline_desc );
	return;
    }

    if ( !str_cmp( arg, "read" ) )
    {
	bool fAll;

        argstr = one_argument( argstr, arg1 );
        victim = find_comment_target( ch, arg1, &offline_desc );
	if (!victim)
	{
	   send_to_char("No such player.\n", ch);
	   return;
	}

        if ( IS_NPC(victim) || !victim->pcdata )
        {
	    send_to_char("No comments about mobs\n", ch);
	    release_comment_target( victim, offline_desc );
	    return;
        }

	if ( get_trust(victim) >= get_trust( ch ) )
	{
	  send_to_char( "You're not of the right caliber to do this...\n", ch );
	  release_comment_target( victim, offline_desc );
	  return;
	}

	if ( !victim->pcdata->comments )
	{
	  send_to_char( "There are no relevant comments.\n", ch );
	  release_comment_target( victim, offline_desc );
	  return;
	}



	if ( !str_cmp( argstr, "all" ) )
	{
	    fAll = TRUE;
	    anum = 0;
	}
	else
	if ( is_number( argstr ) )
	{
	    fAll = FALSE;
	    anum = strtoi( argstr );
	}
	else
	{
	    send_to_char( "Note read which number?\n", ch );
	    release_comment_target( victim, offline_desc );
	    return;
	}

	vnum = 0;
	for ( pnote = victim->pcdata->comments; pnote; pnote = pnote->next )
	{
	    vnum++;
	    if ( vnum == anum || fAll )
	    {
		ch_printf( ch, "[%3d] %s: %s\n%s\nTo: %s\n",
		    vnum,
		    pnote->sender,
		    pnote->subject,
		    pnote->date,
		    pnote->to_list
		    );
                send_to_char( pnote->text ? pnote->text : "", ch );
                if ( !fAll )
                {
                    release_comment_target( victim, offline_desc );
                    return;
                }
	    }
	}

	if ( !fAll )
	    send_to_char( "No such comment.\n", ch );
	release_comment_target( victim, offline_desc );
	return;
    }

    if ( !str_cmp( arg, "write" ) )
    {
	note_attach( ch );
	ch->substate = SUB_WRITING_NOTE;
	ch->dest_buf = ch->pcdata->pnote;
	start_editing( ch, ch->pcdata->pnote->text ? ch->pcdata->pnote->text : "" );
	return;
    }

    if ( !str_cmp( arg, "subject" ) )
    {
	note_attach( ch );
	STRFREE( ch->pcdata->pnote->subject );
	ch->pcdata->pnote->subject = STRALLOC( argstr );
	send_to_char( "Ok.\n", ch );
	return;
    }

    if ( !str_cmp( arg, "to" ) )
    {
	note_attach( ch );
	STRFREE( ch->pcdata->pnote->to_list );
	ch->pcdata->pnote->to_list = STRALLOC( argstr );
	send_to_char( "Ok.\n", ch );
	return;
    }

    if ( !str_cmp( arg, "clear" ) )
    {
	if ( ch->pcdata->pnote )
	{
	    STRFREE( ch->pcdata->pnote->text );
	    STRFREE( ch->pcdata->pnote->subject );
	    STRFREE( ch->pcdata->pnote->to_list );
	    STRFREE( ch->pcdata->pnote->date );
	    STRFREE( ch->pcdata->pnote->sender );
	    DISPOSE( ch->pcdata->pnote );
	}
	ch->pcdata->pnote = NULL;

	send_to_char( "Ok.\n", ch );
	return;
    }

    if ( !str_cmp( arg, "show" ) )
    {
	if ( !ch->pcdata->pnote )
	{
	    send_to_char( "You have no comment in progress.\n", ch );
	    return;
	}

	ch_printf( ch, "%s: %s\nTo: %s\n",
	    ch->pcdata->pnote->sender,
	    ch->pcdata->pnote->subject,
	    ch->pcdata->pnote->to_list
	    );
	send_to_char( ch->pcdata->pnote->text ? ch->pcdata->pnote->text : "", ch );
	return;
    }

    if ( !str_cmp( arg, "post" ) )
    {
	char *strtime;

	if ( !ch->pcdata->pnote )
	{
	    send_to_char( "You have no comment in progress.\n", ch );
	    return;
	}

        argstr = one_argument(argstr, arg1);
        victim = find_comment_target( ch, arg1, &offline_desc );
	if (!victim)
	{
	   send_to_char("No such player.\n", ch);
	   return;
	}

        if ( IS_NPC(victim) || !victim->pcdata )
        {
	    send_to_char("No comments about mobs\n", ch);
	    release_comment_target( victim, offline_desc );
	    return;
        }

	if (  get_trust(victim) > get_trust( ch ) )
	{
	  send_to_char( "You're not of the right caliber to do this...\n", ch );
	  release_comment_target( victim, offline_desc );
	  return;
	}

	/* act( AT_ACTION, "$n posts a note.", ch, NULL, NULL, TO_ROOM ); */

        strtime = ctime( &current_time );
        std::string date = strtime ? strtime : "";
        if ( !date.empty() && date.back() == '\n' )
            date.pop_back();
        if ( ch->pcdata->pnote->date )
            STRFREE( ch->pcdata->pnote->date );
        ch->pcdata->pnote->date = STRALLOC( date );

	pnote		= ch->pcdata->pnote;
	ch->pcdata->pnote	= NULL;


	/* LIFO to make life easier */
	pnote->next = victim->pcdata->comments;
        if (victim->pcdata->comments)
	   victim->pcdata->comments->prev = pnote;
        pnote->prev = NULL;
        victim->pcdata->comments = pnote;

        if ( !save_char_obj( victim ) )
            send_to_char( "Warning: unable to save target player file.\n", ch );
        else
            send_to_char( "Ok.\n", ch );

	release_comment_target( victim, offline_desc );
	return;
    }

    if ( !str_cmp( arg, "remove" ) )
    {
        argstr = one_argument(argstr, arg1);
        victim = find_comment_target( ch, arg1, &offline_desc );
	if (!victim)
	{
	   send_to_char("No such player.\n", ch);
	   return;
	}

        if ( IS_NPC(victim) || !victim->pcdata )
        {
	    send_to_char("No comments about mobs\n", ch);
	    release_comment_target( victim, offline_desc );
	    return;
        }

	if (  (get_trust(victim) >= get_trust( ch ) )
           || get_trust( ch ) < LEVEL_GREATER )
	{
	  send_to_char( "You're not of the right caliber to do this...\n", ch );
	  release_comment_target( victim, offline_desc );
	  return;
	}

	/*argument = one_argument(argument, arg); */
	if ( !is_number( argstr ) )
	{
	    send_to_char( "Comment remove which number?\n", ch );
	    release_comment_target( victim, offline_desc );
	    return;
	}

	anum = strtoi( argstr );
	vnum = 0;
	for ( pnote = victim->pcdata->comments; pnote; pnote = pnote->next )
	{
	    vnum++;
	    if ( vnum == anum )
	    {
		comment_remove( ch, victim, pnote );
		send_to_char( "Ok.\n", ch );
		/* act( AT_ACTION, "$n removes a note.", ch, NULL, NULL, TO_ROOM ); */
		release_comment_target( victim, offline_desc );
		return;
	    }
	}

	send_to_char( "No such comment.\n", ch );
	release_comment_target( victim, offline_desc );
	return;
    }

    send_to_char( "Huh?  Type 'help comment' for usage (i hope!).\n", ch );
    return;
}


void fwrite_comments( CHAR_DATA *ch, FILE *fp )
{
NOTE_DATA *pnote;

   if( !ch || !ch->pcdata || !ch->pcdata->comments || !fp )
      return;

   for(pnote=ch->pcdata->comments;pnote;pnote=pnote->next)
   {
       fprintf( fp,"#COMMENT\n" );
       fprintf( fp,"sender	%s~\n",pnote->sender);
       fprintf( fp,"date  	%s~\n",pnote->date);
       fprintf( fp,"to     	%s~\n",pnote->to_list);
       fprintf( fp,"subject	%s~\n",pnote->subject);
       fprintf( fp,"text\n%s~\n",pnote->text);
   }
   return;
}

void fread_comment( CHAR_DATA *ch, FILE *fp )
{
    NOTE_DATA *pnote = NULL;

    if( !ch || IS_NPC( ch ) || !ch->pcdata || !fp )
      return;

    for ( ; ; )
    {
	int letter;

	do
	{
	    letter = getc( fp );
	    if ( letter == EOF || feof(fp) )
	    {
		return;
	    }
	}
	while ( isspace( static_cast<unsigned char>( letter ) ) );
	ungetc( letter, fp );

	CREATE( pnote, NOTE_DATA, 1 );

	if ( str_cmp( fread_word( fp ), "sender" ) )
	    break;
	pnote->sender	= fread_string( fp );

	if ( str_cmp( fread_word( fp ), "date" ) )
	    break;
	pnote->date	= fread_string( fp );

	if ( str_cmp( fread_word( fp ), "to" ) )
	    break;
	pnote->to_list	= fread_string( fp );

	if ( str_cmp( fread_word( fp ), "subject" ) )
	    break;
	pnote->subject	= fread_string( fp );

	if ( str_cmp( fread_word( fp ), "text" ) )
	    break;
	pnote->text	= fread_string( fp );

	pnote->next		= ch->pcdata->comments;
	if ( pnote->next )
	    pnote->next->prev	= pnote;
	pnote->prev		= NULL;
	ch->pcdata->comments	= pnote;
	return;
    }

    bug( "fread_comment: bad key word. strap in!" );
    if ( pnote )
    {
        if ( pnote->text )        STRFREE( pnote->text );
        if ( pnote->subject )     STRFREE( pnote->subject );
        if ( pnote->to_list )     STRFREE( pnote->to_list );
        if ( pnote->date )        STRFREE( pnote->date );
        if ( pnote->sender )      STRFREE( pnote->sender );
        if ( pnote->yesvotes )    STR_DISPOSE( pnote->yesvotes );
        if ( pnote->novotes )     STR_DISPOSE( pnote->novotes );
        if ( pnote->abstentions ) STR_DISPOSE( pnote->abstentions );
        DISPOSE( pnote );
    }
    /* exit( 1 ); */
}




/*
<758hp 100m 690mv> <#10316> loadup boo
Log: Haus: loadup boo
Log: Reading in player data for: Boo
Done.
<758hp 100m 690mv> <#10316> poke boo
You poke him in the ribs.
<758hp 100m 690mv> <#10316> comment subject boo's a nutcase!
Ok.
<758hp 100m 690mv> <#10316> comment to all
Ok.
<758hp 100m 690mv> <#10316> comment write
Begin entering your text now (/? = help /s = save /c = clear /l = list)
-----------------------------------------------------------------------
> He transed shimmy to temple square!
> /s
Done.
<758hp 100m 690mv> <#10316> comment post boo
Ok.
<758hp 100m 690mv> <#10316> comment list boo
 1) Haus: boo's a nutcase!
<758hp 100m 690mv> <#10316> comment read boo 1
[  1] Haus: boo's a nutcase!
Sun Jun 25 18:26:54 1995
To: all
He transed shimmy to temple square!
<758hp 100m 690mv> <#10316> comment remove boo 1
Ok.
<758hp 100m 690mv> <#10316> comment list boo
There are no relevent comments.
*/
