#include <glib.h>
#include <gio/gio.h>
#include <string.h>
#include <stdlib.h>
#include "../src/multiplayer_lobby.h"
static void pump(guint milliseconds){gint64 end=g_get_monotonic_time()+milliseconds*1000;do{while(g_main_context_iteration(NULL,FALSE)){}g_usleep(1000);}while(g_get_monotonic_time()<end);}
static void wait_players(MpRoom *room,guint count){gint64 end=g_get_monotonic_time()+3000000;while(room->players->len!=count&&g_get_monotonic_time()<end)pump(5);g_assert_cmpuint(room->players->len,==,count);}
static void dispose(MpRoom *room){mp_stop(room);mp_unref(room);}
int main(void){
 g_assert_true(mp_text("C — Player"));g_assert_false(mp_text("bad\nname"));g_assert_false(mp_text(""));
 MpRoom *host=mp_new("Host",NULL,NULL);GError *error=NULL;g_assert_true(mp_host(host,"BattleDroids",0,2,&error));g_assert_no_error(error);g_assert_cmpuint(host->port,>,0);g_assert_cmpuint(host->players->len,==,1);
 MpRoom *guest=mp_new("Friend",NULL,NULL);mp_join(guest,"127.0.0.1",host->port);wait_players(host,2);wait_players(guest,2);g_assert_cmpuint(g_socket_get_timeout(g_socket_connection_get_socket(((MpPeer*)g_ptr_array_index(guest->peers,0))->connection)),==,0);g_assert_cmpstr(guest->name,==,"BattleDroids");g_assert_cmpstr(g_ptr_array_index(guest->players,0),==,"Host");g_assert_cmpstr(g_ptr_array_index(guest->players,1),==,"Friend");
 MpRoom *extra=mp_new("Extra",NULL,NULL);mp_join(extra,"127.0.0.1",host->port);pump(250);g_assert_cmpuint(extra->players->len,==,0);g_assert_cmpuint(host->players->len,==,2);dispose(extra);
 dispose(guest);wait_players(host,1);
 MpRoom *second=mp_new("Second",NULL,NULL);mp_join(second,"127.0.0.1",host->port);wait_players(second,2);wait_players(host,2);dispose(host);wait_players(second,0);g_assert_cmpstr(second->message,==,"Disconnected");dispose(second);pump(50);
 host=mp_new("Host",NULL,NULL);g_assert_true(mp_host(host,"Bounded input",0,4,&error));g_assert_no_error(error);
 GSocketClient *raw_client=g_socket_client_new();GSocketConnection *raw=g_socket_client_connect_to_host(raw_client,"127.0.0.1",host->port,NULL,&error);g_assert_no_error(error);g_assert_nonnull(raw);pump(20);g_assert_cmpuint(host->peers->len,==,1);char oversized[600];memset(oversized,'X',sizeof(oversized));g_assert_true(g_output_stream_write_all(g_io_stream_get_output_stream(G_IO_STREAM(raw)),oversized,sizeof(oversized),NULL,NULL,&error));g_assert_no_error(error);pump(100);g_assert_cmpuint(host->peers->len,==,0);g_assert_cmpuint(host->players->len,==,1);g_object_unref(raw);g_object_unref(raw_client);
 /* A cancelled outstanding connect must not call UI callbacks after teardown. */
 MpRoom *cancelled=mp_new("Cancel",NULL,NULL);mp_join(cancelled,"127.0.0.1",host->port);dispose(cancelled);dispose(host);pump(100);
 puts("PASS: real TCP host/join, player list, capacity, leave/rejoin, host shutdown, bounded input and cancellation");return 0;
}
