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
* Advanced string hashing functions (c)1996 D.S.D. Software, written by    *
* Derek Snider for use in SMAUG.					   *
*									   *
* These functions keep track of how many "links" are pointing to the	   *
* memory allocated, and will free the memory if all the links are removed. *
* Make absolutely sure you do not mix use of strdup and free with these    *
* functions, or nasty stuff will happen!				   *
* Most occurances of strdup/str_dup should be replaced with str_alloc, and *
* any free/DISPOSE used on the same pointer should be replaced with	   *
* str_free.  If a function uses strdup for temporary use... it is best if  *
* it is left as is.  Just don't get usage mixed up between conventions.    *
* The hashstr_data size is 8 bytes of overhead.  Don't be concerned about  *
* this as you still save lots of space on duplicate strings.	-Thoric	   *
****************************************************************************/

#include <openssl/sha.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <string>
#include "mud.h"

/* Helper: hash a password with SHA-256 into hex string */
void sha256_hash(const char *password, char out[65])
{
    if (!out)
        return;
    if (!password)
    {
        memset(out, 0, 65);
        return;
    }
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((const unsigned char*)password, strlen(password), hash);
    static const char hex[] = "0123456789abcdef";
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++)
    {
        out[i * 2]     = hex[(hash[i] >> 4) & 0xF];
        out[i * 2 + 1] = hex[hash[i] & 0xF];
    }

    out[64] = '\0';  // null-terminate
}


/*
 * Check hash table for existing occurance of string.
 * If found, increase link count, and return pointer,
 * otherwise add new string to hash table, and return pointer.
 */
char *str_alloc( const char *str )
{
   size_t len, hash, psize;
   struct hashstr_data *ptr;
   struct hashstr_data **table = GameContext::current()->string_hash;

   if (!str)
       return NULL;

   len = strlen(str);
   psize = sizeof(struct hashstr_data);
   hash = len % STR_HASH_SIZE;
   for (ptr = table[hash]; ptr; ptr = ptr->next )
        if ( len == ptr->length && !strcmp(str, (const char *)ptr + psize) )
        {
            if ( ptr->links < 65535 )
                ++ptr->links;
            return (char *) ptr + psize;
        }
   if (len > SIZE_MAX - psize - 1)
       return NULL;
   ptr = (struct hashstr_data *) malloc(len + psize + 1);
   if (!ptr)
   {
       fprintf(stderr, "str_alloc: malloc failed (%zu bytes)\n", len + psize + 1);
       return NULL;
   }
   ptr->links		= 1;
   ptr->length		= len;
   memcpy( (char *) ptr + psize, str, len + 1 );
   ptr->next		= table[hash];
   table[hash]		= ptr;
   return (char *) ptr + psize;
}

char *str_alloc(const std::string& str)
{
    return str_alloc(str.c_str());
}

/*
 * Used to make a quick copy of a string pointer that is known to be already
 * in the hash table.  Function increments the link count and returns the
 * same pointer passed.
 */
char *quick_link( char *str )
{
    size_t len, hash, psize;
    struct hashstr_data *ptr;
    struct hashstr_data **table = GameContext::current()->string_hash;

    if (!str)
    {
        fprintf(stderr, "quick_link: bad pointer\n");
        return NULL;
    }

    len = strlen(str);
    psize = sizeof(struct hashstr_data);
    hash = len % STR_HASH_SIZE;
    for (ptr = table[hash]; ptr; ptr = ptr->next)
    {
        if (len == ptr->length && str == (const char *)ptr + psize)
            break;
    }
    if (!ptr || ptr->links == 0)
    {
        fprintf(stderr, "quick_link: bad pointer\n");
        return NULL;
    }
    if ( ptr->links < 65535 )
        ++ptr->links;
    return str;
}

/*
 * Used to remove a link to a string in the hash table.
 * If all existing links are removed, the string is removed from the
 * hash table and disposed of.
 * returns how many links are left, or -1 if an error occurred.
 */
int str_free( char *str )
{
    size_t len, hash, psize;
    struct hashstr_data *ptr, *prev;
    struct hashstr_data **table = GameContext::current()->string_hash;

    if (!str)
    {
        fprintf(stderr, "str_free: bad pointer\n");
        return -1;
    }

    len = strlen(str);
    psize = sizeof(struct hashstr_data);
    hash = len % STR_HASH_SIZE;
    for (prev = NULL, ptr = table[hash]; ptr; prev = ptr, ptr = ptr->next)
    {
        if (len == ptr->length && str == (const char *)ptr + psize)
            break;
    }
    if (!ptr)
    {
        fprintf(stderr, "str_free: pointer not found for string: %s\n", str);
        return -1;
    }
    if ( ptr->links == 65535 )				/* permanent */
        return ptr->links;
    if ( ptr->links == 0 )
    {
        fprintf(stderr, "str_free: bad pointer\n");
        return -1;
    }
    if ( --ptr->links == 0 )
    {
        if (prev)
            prev->next = ptr->next;
        else
            table[hash] = ptr->next;
        free(ptr);
        return 0;
    }
    return ptr->links;
}

void show_hash( int count )
{
    struct hashstr_data *ptr;
    struct hashstr_data **table = GameContext::current()->string_hash;
    int x, c;

    if (count < 0)
        count = 0;
    if (count > STR_HASH_SIZE)
        count = STR_HASH_SIZE;

    for ( x = 0; x < count; x++ )
    {
        for ( c = 0, ptr = table[x]; ptr; ptr = ptr->next )
            c++;
        fprintf( stderr, " %d", c );
    }
    fprintf( stderr, "\n" );
}

void hash_dump( int hash )
{
    struct hashstr_data *ptr;
    struct hashstr_data **table = GameContext::current()->string_hash;
    char *str;
    int c;

    if ( hash >= STR_HASH_SIZE || hash < 0 )
    {
        fprintf( stderr, "hash_dump: invalid hash size\n" );
        return;
    }
    for ( c = 0, ptr = table[hash]; ptr; ptr = ptr->next, c++ )
    {
        str = (char *)(ptr + 1);
        fprintf( stderr, "Len:%4zu Lnks:%5d Str: %s\n",
          ptr->length, ptr->links, str );
    }
    fprintf( stderr, "Total strings in hash %d: %d\n", hash, c );
}

char *check_hash( const char *str )
{
   static char buf[1024];
   size_t len, hash, psize;
   int p = 0, c;
   struct hashstr_data *ptr, *fnd;
   struct hashstr_data **table = GameContext::current()->string_hash;

   buf[0] = '\0';
   if (!str)
   {
       snprintf( buf, sizeof(buf), "(null) not found.\n" );
       return buf;
   }
   len = strlen(str);
   psize = sizeof(struct hashstr_data);
   hash = len % STR_HASH_SIZE;
   for (fnd = NULL, ptr = table[hash], c = 0; ptr; ptr = ptr->next, c++ )
     if ( len == ptr->length && !strcmp(str, (const char *)ptr + psize) )
     {
        fnd = ptr;
        p = c + 1;
     }
   if ( fnd )
     snprintf( buf, sizeof(buf), "Hash info on string: %.512s%s\nLinks: %d  Position: %d/%d  Hash: %zu  Length: %zu\n",
          str, (len > 512) ? "..." : "", fnd->links, p, c, hash, fnd->length );
   else
     snprintf( buf, sizeof(buf), "%.900s%s not found.\n", str, (len > 900) ? "..." : "" );
   return buf;
}

char *hash_stats( )
{
    static char buf[1024];
    struct hashstr_data *ptr;
    struct hashstr_data **table = GameContext::current()->string_hash;
    int x;
    size_t total, totlinks, unique, bytesused, wouldhave, hilink, saved;

    totlinks = unique = total = bytesused = wouldhave = hilink = 0;
    for ( x = 0; x < STR_HASH_SIZE; x++ )
    {
        for ( ptr = table[x]; ptr; ptr = ptr->next )
        {
           total++;
           if ( ptr->links == 1 )
             unique++;
           if ( ptr->links > hilink )
             hilink = ptr->links;
           totlinks += ptr->links;
           bytesused += (ptr->length + 1 + sizeof(struct hashstr_data));
           wouldhave += ( ( ptr->links * sizeof(struct hashstr_data) ) + ( ptr->links * ( ptr->length + 1 ) ) );
        }
    }
    saved = (wouldhave >= bytesused) ? (wouldhave - bytesused) : 0;
    snprintf( buf, sizeof(buf),
        "Hash strings allocated:%8zu  Total links  : %zu\nString bytes allocated:%8zu  Bytes saved  : %zu\nUnique (wasted) links :%8zu  Hi-Link count: %zu\n",
        total, totlinks, bytesused, saved, unique, hilink );
    return buf;
}

void hash_unique( int count)
{
    int nolinks = 0;
    struct hashstr_data **table = GameContext::current()->string_hash;
    for (int hash = 0; hash < STR_HASH_SIZE && nolinks < count; ++hash)
    {
        for (hashstr_data *ptr = table[hash]; ptr && nolinks < count; ptr = ptr->next)
        {
            const char *s = (const char *)ptr + sizeof(struct hashstr_data);

            if (ptr->links == 1)
            {
                fprintf(stderr, "hash=%d len=%zu links=%d str=[%s]\n",
                       hash, ptr->length, ptr->links, s);
                nolinks++;
            }
        }
    }
    return;
}

void show_high_hash( int top )
{
    struct hashstr_data *ptr;
    struct hashstr_data **table = GameContext::current()->string_hash;
    int x;
    char *str;

    for ( x = 0; x < STR_HASH_SIZE; x++ )
        for ( ptr = table[x]; ptr; ptr = ptr->next )
          if ( top <= 0 || (unsigned int)ptr->links >= (unsigned int)top )
          {
             str = (char *)(ptr + 1);
             fprintf( stderr, "Links: %5d  String: >%s<\n", ptr->links, str );
          }
}

bool in_hash_table( const char *str )
{
   size_t len, hash, psize;
   struct hashstr_data *ptr;
   struct hashstr_data **table = GameContext::current()->string_hash;

   if (!str)
       return FALSE;
   len = strlen( str );
   psize = sizeof( struct hashstr_data );
   hash = len % STR_HASH_SIZE;
   for( ptr = table[hash]; ptr; ptr = ptr->next )
      if( len == ptr->length && str == ( (const char *)ptr + psize ) )
         return TRUE;
   return FALSE;
}