/**
 * @brief ATMI API functions
 *
 * @file atmi.c
 */
/* -----------------------------------------------------------------------------
 * Enduro/X Middleware Platform for Distributed Transaction Processing
 * Copyright (C) 2009-2016, ATR Baltic, Ltd. All Rights Reserved.
 * Copyright (C) 2017-2023, Mavimax, Ltd. All Rights Reserved.
 * This software is released under one of the following licenses:
 * AGPL (with Java and Go exceptions) or Mavimax's license for commercial use.
 * See LICENSE file for full text.
 * -----------------------------------------------------------------------------
 * AGPL license:
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU Affero General Public License, version 3 as published
 * by the Free Software Foundation;
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY
 * WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
 * PARTICULAR PURPOSE. See the GNU Affero General Public License, version 3
 * for more details.
 *
 * You should have received a copy of the GNU Affero General Public License along 
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
 *
 * -----------------------------------------------------------------------------
 * A commercial use license is available from Mavimax, Ltd
 * contact@mavimax.com
 * -----------------------------------------------------------------------------
 */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#include <atmi.h>

#include <ndrstandard.h>
#include <atmi_tls.h>
#include <atmi_int.h>
#include <ndebug.h>
#include <Exfields.h>
#include <xa_cmn.h>
#include <tperror.h>
#include <atmi_tls.h>
#include <ubf.h>
#include <view2exjson.h>
/*---------------------------Externs------------------------------------*/
/*---------------------------Macros-------------------------------------*/
#define API_ENTRY {ndrx_TPunset_error(); \
    /*ATMI_TLS_ENTRY; - no need, as unset error already did.. */\
    if (!G_atmi_tls->G_atmi_is_init) { \
        /* this means this is dirty client call, do the init */\
        NDRX_DBG_INIT(("ATMI", ""));\
        entry_status=tpinit(NULL);\
    }\
}\

/** Apply effective next timeout, if any set. TLS is must have  */
#define TIMEOUT_ENTRY   do { G_atmi_tls->tout_next_eff=G_atmi_tls->tout_next;} while (0)

/** Reset the next timeout. TLS is must have */
#define TIMEOUT_EXIT    do { G_atmi_tls->tout_next=EXFAIL; G_atmi_tls->tout_next_eff=EXFAIL;} while (0)
/*---------------------------Enums--------------------------------------*/
/*---------------------------Typedefs-----------------------------------*/
/*---------------------------Globals------------------------------------*/
/*---------------------------Statics------------------------------------*/
/*---------------------------Prototypes---------------------------------*/

/**
 * API entry for tpacall
 * Currently tpacall does not automatically suspend global transaction.
 * @param svc
 * @param data
 * @param len
 * @param flags
 * @return
 */
expublic int tpacall (char *svc, char *data, long len, long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    
    API_ENTRY;
    TIMEOUT_ENTRY;
    
    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    if (G_atmi_tls->G_atmi_xa_curtx.txinfo && (flags & TPNOREPLY)
        /* Bug #827 */
        && !(flags & TPNOTRAN))
    {
        ndrx_TPset_error_msg(TPEINVAL, "Flag TPNOREPLY is not supported in "
                "global transaction mode");
        EXFAIL_OUT(ret);
    }
    
    /*flags|=TPNOREPLY;  force that we do not wait for answer! - not needed here really!
     causes problems with serice async replies!, See doc for tpacall! */
            
    /* no reply queue */
    ret=ndrx_tpacall(svc, data, len, flags, NULL, EXFAIL, 0, NULL, 0, 0, 0, 0,
            NULL);
    
out:
            
    TIMEOUT_EXIT;
    return ret;
}

/**
 * Extended version of tpacall, allow extradata + event posting.
 * @param svc
 * @param data
 * @param len
 * @param flags
 * @param extradata (say user0) string
 * @param user1 user data field 1 (only for request)
 * @param user2 user data field 2 (only for request)
 * @param user3 user data field 3
 * @param user4 user data field 4
 * @return
 */
expublic int tpacallex (char *svc, char *data, 
        long len, long flags, char *extradata, int dest_node, int ex_flags,
        int user1, long user2, int user3, long user4)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    
    API_ENTRY;
    TIMEOUT_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    if (G_atmi_tls->G_atmi_xa_curtx.txinfo && (flags & TPNOREPLY) 
        /* Bug #827 */
        && !(flags & TPNOTRAN))
    {
        ndrx_TPset_error_msg(TPEINVAL, "Flag TPNOREPLY is not supported in "
                "global transaction mode");
        EXFAIL_OUT(ret);
    }

    /*flags|=TPNOREPLY;  force that we do not wait for answer! - not needed here really!
     causes problems with serice async replies!, See doc for tpacall! */
    
    /* no reply queue */
    ret=ndrx_tpacall(svc, data, len, flags, extradata, dest_node, ex_flags, 
            NULL, user1, user2, user3, user4, NULL);
    
out:
            
    TIMEOUT_EXIT;
    return ret;
}

/**
 * API entry for tpalloc
 * @param type
 * @param subtype
 * @param len
 * @return
 */
expublic char * tpalloc (char *type, char *subtype, long len)
{
    char *ret=NULL;
    /* int entry_status=EXSUCCEED; */
    
/* Allow to skip initialisation - this for for clt init (using tpalloc for buffer request)
    API_ENTRY;
    if (SUCCEED!=entry_status)
    {
        ret=NULL;
        goto out;
    }
 */   
    /* clear previous errors */
    if (NULL!=G_atmi_tls)
    {
        ndrx_TPunset_error();
    }
    ret=ndrx_tpalloc(NULL, type, subtype, len);

out:
    return ret;
}

/**
 * API entry for tprealloc
 * @param type
 * @param subtype
 * @param len
 * @return
 */
expublic char * tprealloc (char *buf, long len)
{
    char * ret=NULL;
    int entry_status=EXSUCCEED;
    
    API_ENTRY;
    if (EXSUCCEED!=entry_status)
    {
        ret=NULL;
        goto out;
    }
    
    ret=ndrx_tprealloc(buf, len);
    
out:
    return ret;
}

/**
 * API version of tpcall
 * Extended with new flag: TPTRANSUSPEND - suspend global TX in progress.
 *          Usable only in sync mode.
 * @param svc
 * @param idata
 * @param ilen
 * @param odata
 * @param olen
 * @param flags
 * @return SUCCEED/FAIL
 */
expublic int tpcall (char *svc, char *idata, long ilen,
                char **odata, long *olen, long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    TIMEOUT_ENTRY;
    
    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    /* Check some other parameters */
    if (olen==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "olen cannot be null");
        ret=EXFAIL;
        goto out;
    }
    
    /* Check some other parameters */
    if (odata==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "odata cannot be null");
        ret=EXFAIL;
        goto out;
    }
    
    if (flags & TPNOREPLY)
    {
        ndrx_TPset_error_msg(TPEINVAL, "TPNOREPLY cannot be used with tpcall()");
        ret=EXFAIL;
        goto out;
    }

    ret=ndrx_tpcall (svc, idata, ilen, odata, olen, flags, NULL, 0, 0, 0, 0, 0, 0);
    
out:
    TIMEOUT_EXIT;
    return ret;
}

/**
 * API version of tpgetrply
 * @param cd
 * @param data
 * @param len
 * @param flags
 * @return SUCCEED/FAIL
 */
expublic int tpgetrply (int *cd, char **data, long *len, long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    TIMEOUT_ENTRY;
    
    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }

    if (cd==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "cd cannot be null");
        ret=EXFAIL;
        goto out;
    }

    if (data==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "data cannot be null");
        ret=EXFAIL;
        goto out;
    }

    if (len==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "len cannot be null");
        ret=EXFAIL;
        goto out;
    }

    if (flags & TPGETANY)
        ret=ndrx_tpgetrply (cd, EXFAIL, data, len, flags, NULL);
    else if (*cd <= 0 )
    {
        ndrx_TPset_error_msg(TPEINVAL, "*cd <= 0");
        ret=EXFAIL;
        goto out;
    }
    else if (*cd >= MAX_ASYNC_CALLS )
    {
        ndrx_TPset_error_fmt(TPEINVAL, "*cd >= %d", MAX_ASYNC_CALLS);
        ret=EXFAIL;
        goto out;
    }
    else
    {
        ret=ndrx_tpgetrply (cd, *cd, data, len, flags, NULL);
    }
        
out:
    
    TIMEOUT_EXIT;
    return ret;
}

/**
 * API version of tpcall
 * @param svc
 * @param idata
 * @param ilen
 * @param odata
 * @param olen
 * @param flags
 * @param extradata - extra data to be passed over the call
 * @return SUCCEED/FAIL
 */
expublic int tpcallex (char *svc, char *idata, long ilen,
                char * *odata, long *olen, long flags,
                char *extradata, int dest_node, int ex_flags,
                int user1, long user2, int user3, long user4)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;
    
    TIMEOUT_ENTRY;
    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    /* Check some other parameters */
    if (olen==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "olen cannot be null");
        ret=EXFAIL;
        goto out;
    }
    
    /* Check some other parameters */
    if (odata==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "odata cannot be null");
        ret=EXFAIL;
        goto out;
    }
    
    if (flags & TPNOREPLY)
    {
        ndrx_TPset_error_msg(TPEINVAL, "TPNOREPLY cannot be used with tpcall()");
        ret=EXFAIL;
        goto out;
    }

    ret=ndrx_tpcall (svc, idata, ilen, odata, olen, flags, extradata, 
            dest_node, ex_flags, user1, user2, user3, user4);

out:
            
    TIMEOUT_EXIT;
    return ret;
}

/**
 * Distributed transaction abort.
 * @return SUCCED/FAIL
 */
expublic int tpabort (long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;
    
    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    ret=ndrx_tpabort(flags, EXTRUE);
    
out:
    return ret;
}

/**
 * Set commit return (ATMI API, see tx_set_commit_return() for tx api)
 * @param flags TP_CMT_LOGGED or TP_CMT_COMPLETE
 * @return EXSUCCEED/EXFAIL
 */
expublic int tpscmt(long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;
    
    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    ret=ndrx_tpscmt(flags);
    
out:
    return ret;
}

/**
 * Fill in transaction info block
 * @param txinfo
 * @return TX_OK/
 */
expublic int tx_info(TXINFO * txinfo)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;
    
    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    ret=ndrx_tx_info(txinfo);
    
out:
    return ret;
}
    
/**
 * Distributed transaction begin
 * @return SUCCEED/FAIL
 */
expublic int tpbegin (unsigned long timeout, long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;
    
    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    ret=ndrx_tpbegin(timeout, flags);
    
out:
    return ret;
}

/**
 * Distro transaction commit
 * @return SUCCED/FAIL
 */
expublic int tpcommit (long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;
    
    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    ret=ndrx_tpcommit(flags);
    
out:
    return ret;
}

/**
 * Open XA interface
 * @return SUCCEED/FAIL
 */
expublic int tpopen (void)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;
    
    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    ret=ndrx_tpopen();
    
out:
    return ret;
}


/**
 * Close XA interface
 * @return
 */
expublic int tpclose (void)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    
    if (NULL==G_atmi_tls || 
            !G_atmi_tls->G_atmi_is_init || !G_atmi_tls->G_atmi_xa_curtx.is_xa_open)
    {
        /* nothing todo */
        NDRX_LOG(log_debug, "tp is not open");
        goto out;
    }
    
    API_ENTRY;
    
    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    ret=ndrx_tpclose();
    
out:
    return ret;
}

/**
 * Return the current status in global tx or not
 * @return	0 - not int tx, 1 - in transaction
 */
expublic int tpgetlev (void)
{
    ndrx_TPunset_error(); /* this early does TLS entry */

    if (G_atmi_tls->G_atmi_xa_curtx.txinfo)
    {
        return 1;
    }

    return 0;
}


/**
 * API entry for tpcancel
 * @param cd
 * @return SUCCEED/FAIL
 */
expublic int tpcancel (int cd)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }

    ret=ndrx_tpcancel (cd);

out:
    return ret;
}

/**
 * tpfree implementation
 * @param buf
 */
expublic void tpfree (char *buf)
{
    ndrx_TPunset_error();

    if (NULL!=buf)
    {
        ndrx_tpfree(buf, NULL);
    }
    else
    {
        NDRX_LOG(log_warn, "Trying to tpfree NULL buffer!");
    }
}

/**
 * tpisautobuf implementation
 * @param buf Typed buffer ptr
 * @return TRUE (automatically allocated buffer), FALSE(0) Manually allocated, -1 FAIL
 */
expublic int tpisautobuf (char *buf)
{
    ndrx_TPunset_error();

    if (NULL!=buf)
    {
        return ndrx_tpisautobuf(buf);
    }
    else
    {
        ndrx_TPset_error_msg(TPEINVAL, "Null buffer passed to tpisautobuf()!");
        return EXFAIL;
    }
}

/**
 * tpterm API entry.
 * We do not do standard initailization.
 * Intentionally we do not do API init here, because we do not wan't that
 * queue gets open for nothing (if this is first API call?)
 * Only not sure how about debug?
 * @return SUCCEED/FAIL
 */
expublic int tpterm (void)
{
    ndrx_TPunset_error();
    return ndrx_tpterm();
}

/**
 * API version of tpconnect
 * @param svc
 * @param data
 * @param len
 * @param flags
 * @return
 */
expublic int tpconnect (char *svc, char *data, long len, long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    ret=ndrx_tpconnect (svc, data, len, flags);

out:
    return ret;
}

/**
 * API version of tprecv
 * @param cd
 * @param data
 * @param len
 * @param flags
 * @param revent
 * @param command_id
 * @return
 */
expublic int tprecv (int cd, char **data,
                        long *len, long flags, long *revent)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    short command_id=ATMI_COMMAND_CONVDATA;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }

    /* Check some other parameters */
    if (data==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "data cannot be null");
        ret=EXFAIL;
        goto out;
    }
/*
    we provider internal len buffer if needed
    if (len==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "len cannot be null");
        ret=EXFAIL;
        goto out;
    }
*/

    ret=ndrx_tprecv (cd, data, len, flags, revent, &command_id, EXFALSE);

out:
    return ret;
}

/**
 * API version of tpsend
 * @param cd
 * @param data
 * @param len
 * @param flags
 * @param revent
 * @return
 */
expublic int tpsend (int cd, char *data, long len, long flags,
                                    long *revent)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }

    ret=ndrx_tpsend (cd, data, len, flags, revent, ATMI_COMMAND_CONVDATA);

out:
    return ret;
}

/**
 * API version of tpdiscon
 * @param cd
 * @param data
 * @param len
 * @param flags
 * @param revent
 * @return
 */
expublic int tpdiscon (int cd)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }

    ret=ndrx_tpdiscon (cd);

out:
    return ret;
}

/**
 * API version of tppost
 * @param eventname
 * @param data
 * @param len
 * @param flags
 * @return
 */
expublic int tppost(char *eventname, char *data, long len, long flags)
{
    long ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }

    ret=ndrx_tppost(eventname, data, len, flags, 0, 0, 0, 0);

out:
    return ret;
}

/**
 * API entry for tpsubscribe
 */
expublic long tpsubscribe(char *eventexpr, char *filter, TPEVCTL *ctl, long flags)
{
    long ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }

    ret=ndrx_tpsubscribe(eventexpr, filter, ctl, flags);

out:
    return ret;
}

/**
 * API version of tpunsubscribe
 */
expublic int tpunsubscribe(long subscription, long flags)
{
    long ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }

    ret=ndrx_tpunsubscribe(subscription, flags);

out:
    return ret;
}

/**
 * Convert Enduro/X identifier to string representation
 * @param str in/out string version of identifier
 * @param bin in/out binary version of identifier
 * @param flags (TPCONVCLTID or TPCONVTRANID or TPCONVXID) and TPTOSTRING
 * @return EXSUCCEED/EXFAIL
 */
expublic int tpconvert (char *str, char *bin, long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        EXFAIL_OUT(ret);
    }
    
    /* Check arguments */
    if (NULL==str)
    {
        ndrx_TPset_error_msg(TPEINVAL, "`str' must not be NULL");
        EXFAIL_OUT(ret);
    }
    
    if (NULL==bin)
    {
        ndrx_TPset_error_msg(TPEINVAL, "`bin' must not be NULL");
        EXFAIL_OUT(ret);
    }
    
    /* check the string value in case if converting from string to bin */
    if (!(flags & TPTOSTRING))
    {
        /* so we are converting from string -> bin. The string must not be empty */
        if (EXEOS==str[0])
        {
            ndrx_TPset_error_msg(TPEINVAL, "Converting from string, `str' is empty!");
            EXFAIL_OUT(ret);
        }
    }
    
    ret=ndrx_tpconvert(str, bin, flags);
            
out:
    return ret;    
}

/**
 * Suspend global XA transaction
 * @param tranid
 * @param flags
 * @return SUCCEED/FAIL
 */
expublic int tpsuspend (TPTRANID *tranid, long flags) 
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    ret = ndrx_tpsuspend (tranid, flags, EXFALSE);
    
out:
    return ret;
}

/**
 * Resume global XA transaction
 * @param tranid
 * @param flags
 * @return SUCCEED/FAIL
 */
expublic int tpresume (TPTRANID *tranid, long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    ret = ndrx_tpresume (tranid, flags);
    
out:
    return ret;
}

/**
 * Return type information to caller.
 * The buffer must be allocated by tpalloc.
 * @param ptr ATMI buffer to test
 * @param type unload type to ()
 * @param subtype unload sub-type to
 * @return number of bytes allocated (or -1 on failure)
 */
expublic long tptypes (char *ptr, char *type, char *subtype)
{
    long ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
   /* 
    * we allow to get infos for null, the type will be NULL
    if (ptr==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "ptr cannot be null");
        ret=EXFAIL;
        goto out;
    }
    */

    ret=ndrx_tptypes(ptr, type, subtype);

out:
    return ret;
}


/**
 * Return current node id
 * @return FAIL = error, >0 node id.
 */
expublic long tpgetnodeid(void)
{
    long ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    ret = G_atmi_env.our_nodeid;
    
out:
    return ret;
}

/**
 * Convert JSON to UBF
 * @param p_ub  output UBF
 * @param buffer    input buffer
 * @return 
 */
expublic int tpjsontoubf(UBFH *p_ub, char *buffer)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;
    
    ret = ndrx_tpjsontoubf(p_ub, buffer, NULL);
    
out:
    return ret;
}

/**
 * Convert UBF to JSON text
 * @param p_ub
 * @param buffer
 * @param bufsize
 * @return 
 */
expublic int tpubftojson(UBFH *p_ub, char *buffer, int bufsize)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;
    
    ret=ndrx_tpubftojson(p_ub, buffer, bufsize, NULL);
    
out:
    return ret;
}

/**
 * Enqueue message
 */
expublic int tpenqueue (char *qspace, char *qname, TPQCTL *ctl, char *data, long len, long flags)
{   
    long ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    ret=ndrx_tpenqueue (qspace, 0, 0, qname, ctl, data, len, flags);

out:
    return ret;

}

/**
 * Dequeue message
 */
expublic int tpdequeue (char *qspace, char *qname, TPQCTL *ctl, char **data, long *len, long flags)
{
    long ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    ret=ndrx_tpdequeue (qspace, 0, 0, qname, ctl, data, len, flags);

out:
    return ret;
}

/**
 * Enqueue message
 */
expublic int tpenqueueex (short nodeid, short srvid, char *qname, TPQCTL *ctl, 
        char *data, long len, long flags)
{   
    long ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    ret=ndrx_tpenqueue ("", nodeid, srvid, qname, ctl, data, len, flags);

out:
    return ret;

}

/**
 * Dequeue message
 */
expublic int tpdequeueex (short nodeid, short srvid, char *qname, TPQCTL *ctl, char **data, long *len, long flags)
{
    long ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    ret=ndrx_tpdequeue ("", nodeid, srvid, qname, ctl, data, len, flags);

out:
    return ret;
}

/* Internal API: */

/**
 * For AIX we have issues with global variable exports
 * But functions work..
 * @return 
 */
expublic tp_command_call_t *ndrx_get_G_last_call(void)
{
    ATMI_TLS_ENTRY;
    
    return &G_atmi_tls->G_last_call;
}

/**
 * Access to atmi lib conf
 * @return 
 */
expublic atmi_lib_conf_t *ndrx_get_G_atmi_conf(void)
{
    ATMI_TLS_ENTRY;
    return &G_atmi_tls->G_atmi_conf;
}

/**
 * Access to to atmi lib env globals
 * @return 
 */
expublic atmi_lib_env_t *ndrx_get_G_atmi_env(void)
{
    return &G_atmi_env;
}

/**
 * Get current ATMI transaction object
 * @return 
 */
expublic atmi_xa_curtx_t *ndrx_get_G_atmi_xa_curtx(void)
{
    ATMI_TLS_ENTRY;
    return &G_atmi_tls->G_atmi_xa_curtx;
}

/**
 * Get accepted connection ATMI object
 * @return 
 */
expublic tp_conversation_control_t *ndrx_get_G_accepted_connection(void)
{
    ATMI_TLS_ENTRY;
    
    return &G_atmi_tls->G_accepted_connection;
}

/**
 * Kill the given context
 * @param context
 * @param flags
 * @return 
 */
expublic void tpfreectxt(TPCONTEXT_T context)
{
    ndrx_tpfreectxt(context);
}

/**
 * Set Enduro/X context for current thread
 * @param context
 * @param flags
 * @return 
 */
expublic int tpsetctxt(TPCONTEXT_T context, long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    /* API_ENTRY; */

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    ret = ndrx_tpsetctxt(context, flags, (CTXT_PRIV_NSTD|CTXT_PRIV_UBF|
            CTXT_PRIV_ATMI|CTXT_PRIV_TRAN));
    
out:
    return ret;
}

/**
 * Get the current context
 * This disconnects current thread from TLS.
 * @param flags
 * @return 
 */
expublic int tpgetctxt(TPCONTEXT_T *context, long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    /* API_ENTRY; */

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }
    
    ret = ndrx_tpgetctxt(context, flags, (CTXT_PRIV_NSTD|CTXT_PRIV_UBF|
            CTXT_PRIV_ATMI|CTXT_PRIV_TRAN));
    
out:
    return ret;
}


/**
 * Get the current context
 * This disconnects current thread from TLS.
 * We will allocate the NSTD & UBF TLSes too
 * @param flags
 * @return 
 */
expublic TPCONTEXT_T tpnewctxt(int auto_destroy, int auto_set)
{
    TPCONTEXT_T ctx = ndrx_atmi_tls_new(NULL, auto_destroy, auto_set);
    
    if (NULL!=ctx)
    {
        atmi_tls_t * ac = (atmi_tls_t *)ctx;
        
        ac->p_nstd_tls = ndrx_nstd_tls_new(auto_destroy, auto_set);
        ac->p_ubf_tls = ndrx_ubf_tls_new(auto_destroy, auto_set);
    }
    
    return ctx;
}

/**
 * Set the request logfile
 * - If data exists and filename exists, then update data buffer and set active 
 *      request logfile to filename
 * - If data does not exists, and filename exists, then set active request logfile
 *      to filename
 * @param data XATMI buffer
 * @param filename new logfile (if no data, then this is source for filename).
 * @param filesvc filename service (optional) - call the XATMI server for 
 *              generating file name and putting into buffer
 * @return SUCCEED/FAIL
 */
expublic int tplogsetreqfile(char **data, char *filename, char *filesvc)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        EXFAIL_OUT(ret);
    }
    
    ret = ndrx_tplogsetreqfile(data, filename, filesvc);
    
out:
    return ret;
}

/**
 * Print UBF buffer to logger
 * @param lev logging level to start print at
 * @param title title of the dump
 * @param p_ub UBF buffer
 */
expublic void tplogprintubf(int lev, char *title, UBFH *p_ub)
{
    ndrx_tplogprintubf(lev, title, p_ub);
}

/**
 * Get the filename from buffer ()
 * @param data
 * @param filename
 * @return SUCCEED (have filename in buffer, 
 */
expublic int tploggetbufreqfile(char *data, char *filename, int bufsize)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;
    
    if (EXSUCCEED!=entry_status)
    {
        EXFAIL_OUT(ret);
    }
    
    ret = ndrx_tploggetbufreqfile(data, filename, bufsize);
    
out:
    return ret;
}

/**
 * Delete the request file from buffer
 * @param data XATMI buffer
 * @return SUCCEED (have filename in buffer, 
 */
expublic int tplogdelbufreqfile(char *data)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        EXFAIL_OUT(ret);
    }
    
    ret = ndrx_tplogdelbufreqfile(data);
    
out:
    return ret;
}


/**
 * Admin call interface, not yet supported.
 * TODO: Implement admin call at the current version
 * @param inbuf
 * @param outbuf
 * @param flags
 * @return 
 */
expublic int tpadmcall(UBFH *inbuf, UBFH **outbuf, long flags)
{
    long ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }   
    ndrx_TPset_error_msg(TPENOENT, "TODO: tpadmcall: Not yet implemented.");
    ret = EXFAIL;

out:
    return ret;
}

/**
 * Retrieve metadata associated with the call.
 * 
 * @param msg buffer to measure
 * @param cibuf field container. This point to NULL or ATMI allocated buffer
 * @param flags RFU
 * @return EXFAIL
 */
expublic int tpgetcallinfo(const char *msg, UBFH **cibuf, long flags)
{
    long ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }   
    
    if (NULL==msg)
    {
        ndrx_TPset_error_fmt(TPEINVAL, "msg call buffer cannot be NULL", msg);
        EXFAIL_OUT(ret);   
    }
    
    /* we will realloc correspondingly */
    if (NULL==cibuf)
    {
        ndrx_TPset_error_fmt(TPEINVAL, "cibuf cannot be null NULL", msg);
        EXFAIL_OUT(ret);   
    }
    
    if (0!=flags && flags!=TPCI_NOEOFERR)
    {
        ndrx_TPset_error_fmt(TPEINVAL, "Flags (%ld) must be 0 or TPCI_NOEOFERR", flags);
        EXFAIL_OUT(ret);
    }
    
    ret=ndrx_tpgetcallinfo(msg, cibuf, flags);

out:
    return ret;
}

/**
 * Attach headers infos to the call
 * @param msg message to which attach meta data
 * @param cibuf meta data storage
 * @param flags RFU
 * @return EXFAIL
 */
expublic int tpsetcallinfo(const char *msg, UBFH *cibuf, long flags)
{
    long ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    
    /* reset the error & allocate TLS if needed */
    ndrx_TPunset_error();

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }   
    
    if (!Bisubf(cibuf))
    {
        ndrx_TPset_error_fmt(TPEINVAL, "obuf %p is not UBF", cibuf);
        EXFAIL_OUT(ret);   
    }
    
    if (NULL==msg)
    {
        ndrx_TPset_error_fmt(TPEINVAL, "msg call buffer cannot be NULL", msg);
        EXFAIL_OUT(ret);   
    }
    
    if (0!=flags)
    {
        ndrx_TPset_error_fmt(TPEINVAL, "Flags (%ld) must be 0", flags);
        EXFAIL_OUT(ret);
    }
    
    ret=ndrx_tpsetcallinfo(msg, cibuf, flags);

out:
    return ret;
}

/**
 * We do not work in auth mode.
 * @return FAIL
 */
expublic int tpchkauth(void)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }   
    
    ret = TPNOAUTH;

out:
    return ret;
}


/**
 * STUB for tpnotify()
 * @param clientid
 * @param data
 * @param len
 * @param flags
 * @return FAIL
 */
expublic int tpnotify(CLIENTID *clientid, char *data, long len, long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    TPMYID myid;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        EXFAIL_OUT(ret);
    }   
    
    if (NULL==clientid)
    {
        NDRX_LOG(log_error, "%s: clientid is NULL!", __func__);
        ndrx_TPset_error_msg(TPEINVAL, "clientid is NULL!");
        
        EXFAIL_OUT(ret);
    }
    
    if (EXSUCCEED!=ndrx_myid_parse(clientid->clientdata, &myid, EXFALSE))
    {
        NDRX_LOG(log_error, "%s: Failed to parse my_id!", __func__);
        ndrx_TPset_error_fmt(TPEINVAL, "Failed to parse: [%s]", clientid->clientdata);
        
        EXFAIL_OUT(ret);
    }
       
    if (EXSUCCEED!=ndrx_tpnotify(clientid, &myid, NULL, data, len, flags,
            myid.nodeid, NULL, NULL, NULL, 0L))
    {
        NDRX_LOG(log_error, "_tpnotify - failed!");
        EXFAIL_OUT(ret);
    }

out:

    NDRX_LOG(log_debug, "%s returns %d", __func__, ret);

    return ret;
}

/**
 * Set handler for unsolicited messages
 * @param disp message hander (if processing allowed) or NULL (if no delivery needed)
 * @return previous handler
 */
expublic void (*tpsetunsol (void (*disp) (char *data, long len, long flags))) (char *data, long len, long flags)
{
    void * ret=NULL;
    int entry_status=EXSUCCEED;
    API_ENTRY;
            
    if (EXSUCCEED!=entry_status)
    {
        ret=(void *)TPUNSOLERR;
        goto out;
    }
    
    ret = (void *)G_atmi_tls->p_unsol_handler;
    
    G_atmi_tls->p_unsol_handler = disp;
    
    NDRX_LOG(log_debug, "%s: new disp=%p old=%p", 
            __func__, G_atmi_tls->p_unsol_handler, ret);

out:
    return (void (*) (char *, long, long))ret;
}

/**
 * Return constant for tpsetunsol()
 * @param data
 * @param len
 * @param flags
 */
expublic void ndrx_ndrx_tmunsolerr_handler (char *data, long len, long flags)
{
    NDRX_LOG(log_debug, "ndrx_ndrx_tmunsolerr_handler() - TPUNSOLERR called");
}

/**
 * Check unsolicited messages by client
 * @return -1 on error, or number of messages processed
 */
expublic int tpchkunsol(void) 
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        EXFAIL_OUT(ret);
    }   
    
    /* Bug #269 - return the number of messages processed... 
     * The default mode is not blocked.
     */
    ret=ndrx_tpchkunsol(TPNOBLOCK);
    
    if (ret<0)
    {
        NDRX_LOG(log_error, "ndrx_tpchkunsol failed");
        EXFAIL_OUT(ret);
    }

out:
    return ret;
}

/**
 * Broadcast the message to matched clients
 * @param lmid optional nodeid can be NULL (matches all), emtpy (matches all), 
 * or exact match or regexp match.
 * @param usrname not used can be null or set or empty
 * @param cltname client name can be NULL or empty (matches all). Or regexp match
 * @param data tpalloc allocated buffer
 * @param len data len
 * @param flags flags like TPNOBLOCK and TPREGEXMATCH
 * @return SUCCEED/FAIL
 */
expublic int tpbroadcast(char *lmid, char *usrname, char *cltname,
  char *data,  long len, long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        EXFAIL_OUT(ret);
    }   
    
    if (EXSUCCEED!=ndrx_tpbroadcast_local(lmid, usrname, cltname, 
            data,  len, flags, 0))
    {
        NDRX_LOG(log_error, "ndrx_tpbroadcast_local failed");
        EXFAIL_OUT(ret);
    }

out:
    return ret;
}

/**
 * Convert view to JSON
 * @param cstruct view object
 * @param view view name
 * @param buffer output buffer
 * @param bufsize output buffer size
 * @param flags 0 or BVACCESS_NOTNULL for NULL access mode
 * @return 0 on succeed, -1 on fail
 */
expublic int tpviewtojson(char *cstruct, char *view, char *buffer,  
        int bufsize, long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;
    
    if (NULL==cstruct)
    {
        NDRX_LOG(log_error, "cstruct is NULL");
        ndrx_TPset_error_fmt(TPEINVAL, "cstruct is NULL");
        EXFAIL_OUT(ret);
    }
    
    if (NULL==view || EXEOS==view[0])
    {
        NDRX_LOG(log_error, "view is NULL or empty");
        ndrx_TPset_error_fmt(TPEINVAL, "view is NULL or empty");
        EXFAIL_OUT(ret);
    }
    
    if (NULL==buffer)
    {
        NDRX_LOG(log_error, "buffer is NULL");
        ndrx_TPset_error_fmt(TPEINVAL, "buffer is NULL");
        EXFAIL_OUT(ret);
    }
    
    
    ret = ndrx_tpviewtojson(cstruct, view, buffer,  bufsize, flags, NULL);
    
out:
    return ret;
}

/**
 * Convert json to view 
 * @param view view name (output)
 * @param buffer input buffer to parse
 * @return NULL on error, or tpalloc'd VIEW buffer with parsed fields inside.
 */
expublic char* tpjsontoview(char *view, char *buffer)
{
    int ret=EXSUCCEED;
    char *ret_ptr;
    int entry_status=EXSUCCEED;
    API_ENTRY;
    
    if (NULL==view)
    {
        NDRX_LOG(log_error, "view is NULL");
        ndrx_TPset_error_fmt(TPEINVAL, "view is NULL");
        EXFAIL_OUT(ret);
    }
    
    if (NULL==buffer)
    {
        NDRX_LOG(log_error, "buffer is NULL");
        ndrx_TPset_error_fmt(TPEINVAL, "buffer is NULL");
        EXFAIL_OUT(ret);
    }
    
    ret_ptr=ndrx_tpjsontoview(view, buffer, NULL, NULL);
    
out:
    if (EXSUCCEED==ret)
    {
        return ret_ptr;
    }
    else
    {
        return NULL;
    }
}

/**
 * Set ATMI timeout (for tpcall send & receive)
 * WARNING ! No init performed, if called befor tpinit(), you may expect
 * that results will be overwritten by tpinit().
 * @param tout number of seconds to wait
 * @return EXSUCCED/EXFAIL (tpinit fail)
 */
expublic int tptoutset(int tout)
{    
    int ret=EXSUCCEED;
    
    if (tout <=0 )
    {
        ndrx_TPset_error_fmt(TPEINVAL, "tout is <= 0");
        EXFAIL_OUT(ret);
    }
        
    ndrx_tptoutset(tout);
    
out:
    return ret;
}

/**
 * Get current timeout configuration
 * @return EXUSCEED/EXFAIL (in case of tpinit fail)
 */
expublic int tptoutget(void)
{
    int ret;
    
    ret=ndrx_tptoutget();
    
out:
    return ret;
}

/**
 * Convert an JSON representation of a message into a typed message buffer 
 * @param istr JSON representation of a message 
 * @param ilen contains the length of the binary data contained in istr
 * @param obuf typed message buffer
 * @param olen amount of valid data contained in the output buffer
 * @param flags 
 * @return 
 */
expublic int tpimport(char *istr, long ilen, char **obuf, long *olen, long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        EXFAIL_OUT(ret);
    }

    /* Check some other parameters */
    if (istr==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "istr cannot be null");
        EXFAIL_OUT(ret);
    }

    /* Check some other parameters */
    if (obuf==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "obuf cannot be null");
        EXFAIL_OUT(ret);
    }

    ret=ndrx_tpimportex(NULL, istr, ilen, obuf, olen, flags, NULL);

out:
    return ret;
}

/**
 * Convert an JSON representation of a message into a typed message buffer 
 * @param bufctl
 * @param istr JSON representation of a message 
 * @param ilen contains the length of the binary data contained in istr
 * @param obuf typed message buffer
 * @param olen amount of valid data contained in the output buffer
 * @param flags
 * @return 
 */
expublic int tpimportex(ndrx_expbufctl_t *bufctl, char *istr, long ilen, char **obuf, long *olen, long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        EXFAIL_OUT(ret);
    }

    /* Check some other parameters */
    if (istr==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "istr cannot be null");
        EXFAIL_OUT(ret);
    }

    /* Check some other parameters */
    if (obuf==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "obuf cannot be null");
        EXFAIL_OUT(ret);
    }

    ret=ndrx_tpimportex(bufctl, istr, ilen, obuf, olen, flags, NULL);

out:
    return ret;
}

/**
 * Converts a typed message buffer into an externalized JSON representation
 * @param ibuf typed message buffer
 * @param ilen specifies how much of ibuf to export
 * @param ostr pointer to the output JSON
 * @param olen input maximum available size, actual number of bytes written to ostr
 * @param flags 
 * @return 
 */
extern int tpexport(char *ibuf, long ilen, char *ostr, long *olen, long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        EXFAIL_OUT(ret);
    }

    /* Check some other parameters */
    if (ibuf==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "ibuf cannot be null");
        EXFAIL_OUT(ret);
    }

    /* Check some other parameters */
    if (ostr==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "ostr cannot be null");
        EXFAIL_OUT(ret);
    }
    
    ret=ndrx_tpexportex(NULL, ibuf, ilen, ostr, olen, flags, NULL);

out:
    return ret;
}

/**
 * Converts a typed message buffer into an externalized JSON representation
 * @param bufctl 
 * @param ibuf typed message buffer
 * @param ilen specifies how much of ibuf to export
 * @param ostr pointer to the output JSON
 * @param olen input maximum available size, actual number of bytes written to ostr
 * @param flags
 * @return 
 */
extern int tpexportex(ndrx_expbufctl_t *bufctl, 
        char *ibuf, long ilen, char *ostr, long *olen, long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        EXFAIL_OUT(ret);
    }

   /* Check some other parameters */
    if (ibuf==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "ibuf cannot be null");
        EXFAIL_OUT(ret);
    }

    if (ostr==NULL)
    {
        ndrx_TPset_error_msg(TPEINVAL, "ostr cannot be null");
        EXFAIL_OUT(ret);
    }

    if (olen<=0)
    {
        ndrx_TPset_error_msg(TPEINVAL, "olen cannot be 0");
        EXFAIL_OUT(ret);
    }

    ret=ndrx_tpexportex(bufctl, ibuf, ilen, ostr, olen, flags, NULL);

out:
    return ret;
}

/**
 * Read environment variable.
 * On unix it is the same as getenv()
 * @param envname env variable name
 * @return env variable value or NULL if not found
 */
expublic char *tuxgetenv(char *envname)
{
    return getenv(envname);
}

/**
 * Added for compatibility
 * @param flags ?
 * @return always FAIL
 */
expublic int tperrordetail(long flags)
{
    /* STUB function */
    return EXFAIL;
}

/**
 * Basically the same as tpstrerror - it always returns the last err msg
 * @param err ATMI error
 * @param flags RFU
 * @return error detail string
 */
expublic char * tpstrerrordetail(int err, long flags)
{
    return tpstrerror(err);
}

/**
 * User thread app init
 * Added for compatibility
 * @param tpthrinfo
 * @return EXSUCCEED/EXFAIL
 */
expublic int tpappthrinit(TPINIT *tpinfo)
{
    return tpinit(tpinfo);
}

/**
 * User thread terminate
 * Added for compatibility
 * @return EXSUCCEED/EXFAIL
 */
expublic int tpappthrterm(void)
{
    return tpterm();
}

/**
 * Get connection object of custom XA Switch
 * @return NULL in case of connection not open or no custom xa switch used
 *  otherwise it is ptr to connection object
 */
expublic void* tpgetconn(void)
{
    void *ptr = NULL;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        goto out;
    }
    
    if (NULL==G_atmi_env.pf_getconn)
    {
        ndrx_TPset_error_msg(TPENOENT, "getconn callback is not set by driver");
    }
    
    ptr = G_atmi_env.pf_getconn();
    
out:
    
    return ptr;
}

/**
 * Encrypt data block.
 * Currently AES-128 is used, CBC mode
 * In string mode (TPEX_STRING) - input is 0x0 terminated string, on output base64
 * encoded data (output buffer size is checked, but no len provided)
 * @param input input input data
 * @param ilen input string len (not used for TPEX_STRING)
 * @param output output buffer
 * @param olen output buffer len
 * @param flags TPEX_STRING - input & output data is string
 * @return EXSUCCEED/EXFAIL tperror loaded
 */
expublic int tpencrypt(char *input, long ilen, char *output, long *olen, long flags)
{
    int ret = EXSUCCEED;
    /* no API/Client init pls */
    ndrx_TPunset_error();
    
    if (NULL==input)
    {
        ndrx_TPset_error_msg(TPEINVAL, "input cannot be null");
        EXFAIL_OUT(ret);
    }
    
    if (NULL==output)
    {
        ndrx_TPset_error_msg(TPEINVAL, "output cannot be null");
        EXFAIL_OUT(ret);
    }
    
    if (NULL==olen)
    {
        ndrx_TPset_error_msg(TPEINVAL, "olen cannot be null");
        EXFAIL_OUT(ret);
    }
    
    if (!(flags & TPEX_STRING) && ilen <= 0)
    {
        ndrx_TPset_error_fmt(TPEINVAL, "Invalid ilen, expected data size len (%ld)>0", 
                ilen);
        EXFAIL_OUT(ret);
    }
    
    ret=tpencrypt_int(input, ilen, output, olen, flags);
    
out:
    return ret;
}

/**
 * Decrypt data block.
 * Currently AES-128 is used, CBC mode
 * In string mode (TPEX_STRING) - input is 0x0 terminated string with base64 data,
 * on output 0x0 terminate string is provided. No len is provided on output
 * but output buffer size is tested.
 * @param input input data buffer, string or binary data
 * @param ilen input len (only for binary)
 * @param output output buffer
 * @param olen output buffer size, on output len provided (only for binary mode)
 * @param flags TPEX_STRING - input & output data is string
 * @return EXSUCCEED/EXFAIL
 */
expublic int tpdecrypt(char *input, long ilen, char *output, long *olen, long flags)
{
    int ret = EXSUCCEED;
    /* no API/Client init pls */
    ndrx_TPunset_error();
    
    if (NULL==input)
    {
        ndrx_TPset_error_msg(TPEINVAL, "input cannot be null");
        EXFAIL_OUT(ret);
    }
    
    if (NULL==output)
    {
        ndrx_TPset_error_msg(TPEINVAL, "output cannot be null");
        EXFAIL_OUT(ret);
    }
    
    if (NULL==olen)
    {
        ndrx_TPset_error_msg(TPEINVAL, "olen cannot be null");
        EXFAIL_OUT(ret);
    }
    
    if (!(flags & TPEX_STRING) && ilen <= 0)
    {
        ndrx_TPset_error_fmt(TPEINVAL, "Invalid ilen, expected data size len (%ld)>0", 
                ilen);
        EXFAIL_OUT(ret);
    }
    
    ret=tpdecrypt_int(input, ilen, output, olen, flags);
    
out:
    return ret;
}

/**
 * Set next call priority.
 * This affects
 * - tpcall, tpacall, tpconnect, tpforward, tpnotify
 * - for tpbroadcast only first matched recipient will be approached with this
 *   priority.
 * Default is 50
 * 
 * @param prio priority 1..100
 * @param flags TPABSOLUTE (ignored)
 * @return 
 */
expublic int tpsprio(int prio, long flags)
{
    int ret=EXSUCCEED;
    ndrx_TPunset_error();
    
    if ( (flags & ~TPABSOLUTE) !=0 )
    {
        ndrx_TPset_error_fmt(TPEINVAL, "Unsupported flags %ld", flags);
        EXFAIL_OUT(ret);
    }
    
    if (flags & TPABSOLUTE )
    {
        if (prio < NDRX_MSGPRIO_MIN || prio >NDRX_MSGPRIO_MAX)
        {
            ndrx_TPset_error_fmt(TPEINVAL, "prio must be in range %d..%d, got %d", 
                    NDRX_MSGPRIO_MIN, NDRX_MSGPRIO_MAX, prio);
            EXFAIL_OUT(ret);
        }
    }
    else
    {
        if (abs(prio) > NDRX_MSGPRIO_MAX)
        {
            ndrx_TPset_error_fmt(TPEINVAL, "Invalid relative prio, ABS value "
                    "shall be less than or equal to %d", prio,
                    NDRX_MSGPRIO_MAX);
            EXFAIL_OUT(ret);
        }
    }
    
    G_atmi_tls->prio = prio;
    G_atmi_tls->prio_flags = flags;
    
    NDRX_LOG(log_debug, "Next call scheduled with priority %d flags %ld",  
            G_atmi_tls->prio, G_atmi_tls->prio_flags);

out:
    return ret;
}

/**
 * Get priority of the last call
 * If call was not made, default value 50 is returned.
 * @return priority 1..100
 */
expublic int tpgprio(void)
{
    ndrx_TPunset_error();
    return G_atmi_tls->prio_last;
}

/**
 * Set block time.
 * @param blktime time in seconds. Value 0 disables such setting.
 * @param flags flags TPBLK_NEXT or TPBLK_ALL
 * @return 0 on succeed, -1 on error
 */
expublic int tpsblktime(int tout,long flags)
{
    int ret = EXSUCCEED;
    
    ndrx_TPunset_error();
    
    /* validate flags */
    if ( flags & (~ ((long) TPBLK__MASK)))
    {
        NDRX_LOG(log_error, "Invalid flags 0x%x", flags);
        ndrx_TPset_error_fmt(TPEINVAL, "Invalid flags 0x%x",
                flags);
        EXFAIL_OUT(ret);
    }
    
    if (tout < 0)
    {
        NDRX_LOG(log_error, "Invalid blktime %d", tout);
        ndrx_TPset_error_fmt(TPEINVAL, "Invalid blktime %d", tout);
        EXFAIL_OUT(ret);
    }
    
    if (TPBLK_NEXT & flags)
    {
        /* set value for next */
        
        if (0==tout)
        {
            G_atmi_tls->tout_next = EXFAIL;
            NDRX_LOG(log_debug, "Thread next tout disabled");
        }
        else
        {
            G_atmi_tls->tout_next = tout;
            NDRX_LOG(log_debug, "Thread next tout call set to %d", G_atmi_tls->tout_next);
        }
    }
    
    if (TPBLK_ALL & flags)
    {
        if (0==tout)
        {
            G_atmi_tls->tout = EXFAIL;
            NDRX_LOG(log_debug, "Thread specific tout disabled");
        }
        else
        {
            G_atmi_tls->tout = tout;
            NDRX_LOG(log_debug, "Thread specific tout set to %d", G_atmi_tls->tout);
        }
    }
out:
    return ret;
}

/**
 * Get timeout value. If particular setting is not set, 0 return next blocking
 *  call timeout value, either next,all or system wide.
 * @param flags
 * @return 
 */
expublic int tpgblktime(long flags)
{
    int ret = EXSUCCEED;
    
    ndrx_TPunset_error();
    
    /* validate flags */
    if ( flags & (~ ((long) TPBLK__MASK)))
    {
        ndrx_TPset_error_fmt(TPEINVAL, "Invalid flags 0x%x",
                flags);
        EXFAIL_OUT(ret);
    }
    
    if ((flags & TPBLK_NEXT) &&  (flags & TPBLK_ALL))
    {
        ndrx_TPset_error_fmt(TPEINVAL, "Flags 0x%x shall TPBLK_NEXT or TPBLK_ALL",
                flags);
        EXFAIL_OUT(ret);
    }
    
    if (flags & TPBLK_NEXT)
    {
        if (EXFAIL!=G_atmi_tls->tout_next)
        {
            ret = G_atmi_tls->tout_next;
        }
    }
    else if (flags & TPBLK_ALL)
    {
        if (EXFAIL!=G_atmi_tls->tout)
        {
            ret = G_atmi_tls->tout;
        }
    }
    else
    {
        /* Next effective timeout */
        if (EXFAIL!=G_atmi_tls->tout_next)
        {
            /* as yet to be applied to effective */
            ret = G_atmi_tls->tout_next;
        }
        else
        {
            ret = ndrx_tptoutget_eff();
        }
        
        if (EXFAIL==ret)
        {
            /* set the error */
            ndrx_TPset_error_fmt(TPESYSTEM, "Init was not called");
        }
    }
    
out:
    NDRX_LOG(log_debug, "flags 0x%x ret %d", flags, ret);
    return ret;
}

/**
 * Check is given singleton process group locked.
 * @param grpno singleton group number
 * @param flags TPACK
 * @arpam grp_flags group flags (output)
 * @return EXAIL/EXFALSE/>0 locked, seqno
 */
expublic long tpsgislocked(int grpno, long flags, long *grp_flags)
{
    long ret = EXSUCCEED;
    
    ndrx_TPunset_error();
    
     if ( (flags & ~ (TPPG_SGVERIFY|TPPG_NONSGSUCC)) !=0 )
    {
        ndrx_TPset_error_fmt(TPEINVAL, "Unsupported flags %ld", flags);
        EXFAIL_OUT(ret);
    }

    ret = ndrx_tpsgislocked(grpno, flags, grp_flags);

out:
    return ret;
}

/**
 * Perform RM ping
 * @param flags TPEXT_RMPING_PREVRECON or TPEXT_RMPING_MODE2
 * @return EXSUCCED(ping ok), EXFAIL(func or ping fialed), EXTRUE (did reconnect, 
 *  or prevously reconnect if TPEXT_RMPING_PREVRECON was set)
 */
expublic int tpext_rmping(long flags)
{
    int ret=EXSUCCEED;
    int entry_status=EXSUCCEED;
    API_ENTRY;

    if (EXSUCCEED!=entry_status)
    {
        ret=EXFAIL;
        goto out;
    }

    if (!G_atmi_tls->G_atmi_xa_curtx.is_xa_open)
    {
        NDRX_LOG(log_error, "tpext_rmping: - tpopen() was not called!");
        ndrx_TPset_error_msg(TPEPROTO,  "tpext_rmping - tpopen() was not called!");
        ret=EXFAIL;
        goto out;
    }

    if (0!= (flags & ~(TPEXT_RMPING_PREVRECON|TPEXT_RMPING_MODE2))  )
    {
        NDRX_LOG(log_error, "tpext_rmping: invalid flags, "
            "supported 0, TPEXT_RMPING_PREVRECON, TPEXT_RMPING_MODE2");
        ndrx_TPset_error_msg(TPEINVAL,  "tpext_rmping: invalid flags, "
            "supported 0, TPEXT_RMPING_PREVRECON, TPEXT_RMPING_MODE2");
        ret=EXFAIL;
        goto out;
    }

    ret=ndrx_tpext_rmping(flags);

out:

    return ret;
}

/* vim: set ts=4 sw=4 et smartindent: */
