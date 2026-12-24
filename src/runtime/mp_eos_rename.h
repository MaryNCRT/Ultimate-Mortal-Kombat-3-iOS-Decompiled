/* mp_eos_rename.h -- included by mp_eos.c alone, before mp_eos.h: its public
 * calls become eos_*, and mp_lan.c's switch answers to the public names --
 * with LAN on (mponline_set_lan) from the local network, otherwise from
 * these. Port, not in the binary. The pure helpers (mplobby_key_clean,
 * mplobby_go_parts, mplobby_go_stage) keep their names. */
#ifndef UMK3_MP_EOS_RENAME_H
#define UMK3_MP_EOS_RENAME_H
#define mpeos_state            eos_mpeos_state
#define mpeos_start            eos_mpeos_start
#define mpeos_tick             eos_mpeos_tick
#define mpeos_advertise        eos_mpeos_advertise
#define mpeos_unadvertise      eos_mpeos_unadvertise
#define mpeos_lookup           eos_mpeos_lookup
#define mpeos_lookup_result    eos_mpeos_lookup_result
#define mpeos_send             eos_mpeos_send
#define mpeos_recv             eos_mpeos_recv
#define mpeos_players          eos_mpeos_players
#define mplobby_state          eos_mplobby_state
#define mplobby_event          eos_mplobby_event
#define mplobby_serial         eos_mplobby_serial
#define mplobby_create         eos_mplobby_create
#define mplobby_join           eos_mplobby_join
#define mplobby_leave          eos_mplobby_leave
#define mplobby_search         eos_mplobby_search
#define mplobby_set_quick      eos_mplobby_set_quick
#define mplobby_search_quick   eos_mplobby_search_quick
#define mplobby_results        eos_mplobby_results
#define mplobby_info           eos_mplobby_info
#define mplobby_members        eos_mplobby_members
#define mplobby_am_owner       eos_mplobby_am_owner
#define mplobby_set_me         eos_mplobby_set_me
#define mplobby_set_ready      eos_mplobby_set_ready
#define mplobby_set_kh         eos_mplobby_set_kh
#define mplobby_set_rv         eos_mplobby_set_rv
#define mplobby_set_msg        eos_mplobby_set_msg
#define mplobby_set_rules      eos_mplobby_set_rules
#define mplobby_set_name       eos_mplobby_set_name
#define mplobby_set_priv       eos_mplobby_set_priv
#define mplobby_set_key        eos_mplobby_set_key
#define mplobby_kick           eos_mplobby_kick
#define mplobby_invite         eos_mplobby_invite
#define mplobby_invite_got     eos_mplobby_invite_got
#define mplobby_invite_status  eos_mplobby_invite_status
#define mplobby_invites        eos_mplobby_invites
#define mplobby_accept_invite  eos_mplobby_accept_invite
#define mplobby_drop_invite    eos_mplobby_drop_invite
#define mplobby_promote        eos_mplobby_promote
#define mplobby_dissolve       eos_mplobby_dissolve
#define mplobby_leave_now      eos_mplobby_leave_now
#define mplobby_set_room       eos_mplobby_set_room
#define mplobby_set_line       eos_mplobby_set_line
#define mplobby_room           eos_mplobby_room
#define mplobby_line           eos_mplobby_line
#define mplobby_want           eos_mplobby_want
#define mplobby_report         eos_mplobby_report
#define mplobby_vote           eos_mplobby_vote
#define mplobby_call           eos_mplobby_call
#define mplobby_take_call      eos_mplobby_take_call
#endif
