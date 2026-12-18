void view_dashboard(){
  bitmap(14,13,31,30,0);
  textBox(52,13,139,39,18,100,0,field_gps(),false);
  textBox(143,15,184,37,18,97,2,field_battery(),false);
  battery(192,16,228,36);
  box(8,51,224,2);
  textBox(30,60,204,82,20,100,0,"DISTANCE",false);
  textBox(12,87,185,158,91,76,1,field_kmValue(),false);
  textBox(191,125,231,156,27,96,0,"km",false);
  box(8,171,224,2);
  box(128,181,1,50);
  bitmap(14,182,21,24,120);
  textBox(42,180,123,199,15,100,0,"ELAPSED",false);
  textBox(24,201,119,231,32,98,2,field_elapsed(),false);
  bitmap(140,183,26,16,192);
  textBox(176,180,230,199,15,100,0,"ELEV",false);
  textBox(138,201,228,231,31,98,2,field_elev(),false);
}
void view_return(){
  bitmap(13,14,31,29,256);
  textBox(54,10,142,26,16,100,0,"RETURN",false);
  textBox(54,27,142,44,16,100,0,"TO HOME",false);
  box(147,11,1,32);
  battery(159,18,188,34);
  textBox(191,14,230,39,16,99,2,field_battery(),false);
  box(8,51,224,2);
  box(107,65,1,161);
  box(117,150,115,1);
  pointerBox(14,90,100,184,direction());
  textBox(122,62,230,84,16,100,0,"HEADING",false);
  textBox(117,87,231,142,63,86,1,field_heading(),false);
  textBox(122,158,230,177,15,100,0,"HOME DIST",false);
  textBox(120,183,195,220,45,85,0,field_home(),false);
  textBox(199,196,231,218,23,94,0,field_unit(),false);
}
void view_trail(){
  bitmap(12,13,29,27,372);
  textBox(49,14,146,40,16,100,0,"TRAIL MAP",false);
  bitmap(151,14,23,25,480);
  textBox(180,15,231,39,14,100,2,field_gps(),false);
  box(8,51,224,2);
  trail::draw(true);
  bitmap(17,63,22,38,555);
  textBox(147,192,218,210,16,100,1,field_scale(),false);
  ruler(219,222,5);
}
void view_compass(){
  bitmap(14,14,38,23,669);
  textBox(65,8,138,22,14,100,0,"ASC",false);
  textBox(64,23,138,45,21,97,0,field_asc(),false);
  box(144,9,1,35);
  textBox(157,8,231,22,14,100,0,"DESC",false);
  textBox(155,23,231,45,21,97,0,field_desc(),false);
  box(8,51,224,2);
  box(157,65,1,161);
  rose();
  textBox(70,84,90,99,18,100,1,"N",false);
  textBox(70,185,90,202,18,100,1,"S",false);
  textBox(19,132,38,150,18,100,1,"W",false);
  textBox(124,132,141,150,18,100,1,"E",false);
  pointerBox(53,102,105,126,heading,true);
  textBox(37,129,123,161,35,100,1,field_heading(),false);
  textBox(50,165,110,182,18,100,1,field_compass_point(),false);
  bitmap(185,95,22,27,784);
  textBox(163,128,231,145,14,100,1,"ELAPSED",false);
  textBox(163,148,231,179,30,87,1,field_elapsed(),false);
}
void view_elevation(){
  bitmap(11,14,29,26,865);
  textBox(50,10,156,43,21,100,0,"ELEVATION",false);
  textBox(161,12,230,41,16,100,2,field_elev(),false);
  box(8,51,224,2);
  profile();
  textBox(8,59,45,73,13,100,2,field_top(),false);
  textBox(8,104,45,118,13,100,2,field_mid(),false);
  textBox(8,150,45,164,13,100,2,field_bottom(),false);
  textBox(52,163,108,177,13,100,0,"START",false);
  textBox(154,163,226,177,13,100,2,"NOW",false);
  box(8,183,224,2);
  box(118,192,1,38);
  textBox(8,188,113,201,14,100,1,"ASC",false);
  textBox(8,206,113,230,23,100,1,field_asc(),false);
  textBox(124,188,230,201,14,100,1,"DESC",false);
  textBox(124,206,230,230,23,100,1,field_desc(),false);
}
#ifdef HOST_TEST
void view_pause_legacy(){
  bitmap(11,14,29,26,969);
  textBox(50,10,231,43,22,100,0,"PAUSE TRACK?",false);
  box(8,51,224,2);
  textBox(10,77,229,124,25,100,1,"Save route so far?",false);
  option(8,177,115,225,!discard);
  textBox(12,184,111,218,20,100,1,"YES",!discard);
  option(124,177,231,225,discard);
  textBox(128,184,227,218,20,100,1,"NO",discard);
}
#endif
void view_ready(){
  bitmap(11,14,29,26,1073);
  textBox(50,10,156,43,21,100,0,"READY",false);
  textBox(161,12,230,41,16,100,2,field_volts(),false);
  box(8,51,224,2);
  bitmap(22,94,28,33,1177);
  textBox(64,85,227,135,31,100,0,"START GPS",false);
  box(8,169,224,2);
  box(119,181,1,49);
  textBox(8,177,114,194,15,100,1,"SATELLITES",false);
  textBox(8,199,114,229,25,100,1,field_sats(),false);
  textBox(125,177,231,194,15,100,1,"ELEV",false);
  textBox(125,199,231,229,25,100,1,field_elev(),false);
}
void view_recording(){
  bitmap(12,19,14,14,1309);
  box(8,51,224,2);
  textBox(30,60,204,82,20,100,0,"DISTANCE",false);
  textBox(12,87,185,158,91,76,1,field_kmValue(),false);
  textBox(191,125,231,156,27,96,0,"km",false);
  box(8,171,224,2);
  box(128,181,1,50);
  bitmap(14,182,21,24,120);
  textBox(42,180,123,199,15,100,0,"ELAPSED",false);
  textBox(24,201,119,231,32,98,2,field_elapsed(),false);
  bitmap(140,183,26,16,192);
  textBox(176,180,230,199,15,100,0,"ELEV",false);
  textBox(138,201,228,231,31,98,2,field_elev(),false);
  textBox(34,12,80,40,19,100,0,"REC",false);
  textBox(85,12,155,40,15,100,1,field_gps(),false);
  textBox(165,12,230,40,18,100,2,field_volts(),false);
}
void view_paused(){
  bitmap(11,14,29,26,969);
  textBox(50,10,156,43,21,100,0,"PAUSE",false);
  textBox(161,12,230,41,16,100,2,field_volts(),false);
  box(8,51,224,2);
  textBox(10,68,229,116,42,100,1,field_trip(),false);
  textBox(10,126,229,153,26,100,1,field_elapsed_full(),false);
  box(8,175,224,2);
  bitmap(30,192,25,27,1337);
  textBox(62,187,218,224,26,100,1,"RESUME",false);
}
void view_stop_save(){
  bitmap(11,14,29,26,1445);
  textBox(50,10,231,43,22,100,0,"STOP TRACK",false);
  box(8,51,224,2);
  textBox(10,77,229,124,25,100,1,"Save route?",false);
  textBox(10,127,229,150,18,100,1,field_trip(),false);
  option(8,177,115,225,!discard);
  textBox(12,184,111,218,20,100,1,"SAVE",!discard);
  option(124,177,231,225,discard);
  textBox(128,184,227,218,20,100,1,"DELETE",discard);
}
void view_delete_cancel(){
  bitmap(11,14,29,26,1549);
  textBox(50,10,231,43,22,100,0,"DELETE?",false);
  box(8,51,224,2);
  textBox(10,77,229,124,25,100,1,"Delete draft?",false);
  option(8,177,115,225,!discard);
  textBox(12,184,111,218,20,100,1,"CANCEL",!discard);
  option(124,177,231,225,discard);
  textBox(128,184,227,218,20,100,1,"DELETE",discard);
}
void view_saved_return(){
  bitmap(11,14,29,26,1653);
  textBox(50,10,231,43,22,100,0,"TRACK SAVED",false);
  box(8,51,224,2);
  textBox(10,69,229,115,39,100,1,field_trip(),false);
  textBox(10,123,229,149,22,100,1,field_elapsed_full(),false);
  option(8,177,115,225,!discard);
  textBox(12,184,111,218,20,100,1,"RETURN",!discard);
  option(124,177,231,225,discard);
  textBox(128,184,227,218,20,100,1,"NEW",discard);
}
void view_zoom_auto(){
  bitmap(10,15,28,24,1757);
  textBox(45,10,153,41,18,100,0,"TRAIL MAP",false);
  textBox(159,12,231,41,15,100,2,field_gps(),false);
  box(8,51,224,2);
  textBox(9,58,79,75,15,100,0,field_mapState(),false);
  textBox(85,58,154,75,15,100,1,field_zoom(),false);
  textBox(193,57,216,75,15,100,2,"N",false);
  bitmap(221,60,10,14,1853);
  trail::draw(false);
  box(8,195,224,1);
  textBox(8,202,135,229,20,100,0,field_footer(),false);
  textBox(149,198,231,215,14,100,1,field_scale(),false);
  ruler(201,224,4);
}
void view_search(){
  bitmap(11,14,29,26,1073);
  textBox(50,10,231,43,21,100,0,"GPS SEARCH",false);
  box(8,51,224,2);
  textBox(10,63,229,103,32,100,1,field_gps_search(),false);
  textBox(10,110,229,130,17,100,1,field_visible(),false);
  sat_bars(17,140,222,174);
  box(8,184,224,2);
  textBox(10,193,229,228,32,100,1,field_search_time(),false);
}
void view_rec_signal(){
  bitmap(12,19,14,14,1309);
  box(8,51,224,2);
  textBox(30,60,204,82,20,100,0,"DISTANCE",false);
  textBox(12,87,185,158,91,76,1,field_kmValue(),false);
  textBox(191,125,231,156,27,96,0,"km",false);
  box(8,171,224,2);
  box(128,181,1,50);
  bitmap(14,182,21,24,120);
  textBox(42,180,123,199,15,100,0,"ELAPSED",false);
  textBox(24,201,119,231,32,98,2,field_elapsed(),false);
  bitmap(140,183,26,16,192);
  textBox(176,180,230,199,15,100,0,"ELEV",false);
  textBox(138,201,228,231,31,98,2,field_elev(),false);
  textBox(34,12,80,40,19,100,0,"REC",false);
  quality(88,16,109,34);
  textBox(114,12,143,41,17,100,0,field_gps_signal(),false);
  textBox(148,12,230,41,18,100,2,field_volts(),false);
}
void view_gps_3d(){
  bitmap(11,14,29,26,1073);
  textBox(50,10,231,43,19,100,0,"GPS STATUS",false);
  box(8,51,224,2);
  quality(170,17,192,34);
  textBox(199,10,230,41,17,100,2,field_gps_signal(),false);
  textBox(9,59,119,81,20,100,0,field_gps_type(),false);
  textBox(126,59,230,81,19,100,2,field_gps_used_visible(),false);
  sat_bars(10,91,229,125);
  box(8,132,224,1);
  textBox(9,138,109,158,16,100,0,field_hdop(),false);
  textBox(116,138,230,158,16,100,2,field_gps_alt(),false);
  textBox(9,170,55,192,15,100,0,"LAT",false);
  textBox(60,170,230,192,19,100,2,field_lat(),false);
  textBox(9,202,55,224,15,100,0,"LON",false);
  textBox(60,202,230,224,19,100,2,field_lon(),false);
}
void view_calibrate(){
  bitmap(11,14,29,26,1881);
  textBox(50,10,231,43,19,100,0,"COMPASS",false);
  box(8,51,224,2);
  textBox(10,78,229,145,32,100,1,"CALIBRATE",false);
  box(8,175,224,2);
  textBox(9,187,230,224,21,100,1,"ROTATE ALL AXES",false);
}
void view_arrived(){
  bitmap(11,14,29,26,1985);
  textBox(50,10,231,43,19,100,0,"RETURN",false);
  box(8,51,224,2);
  textBox(10,78,229,145,32,100,1,"ARRIVED",false);
  box(8,175,224,2);
  textBox(9,187,230,224,21,100,1,"AT START",false);
}
void view_full(){
  bitmap(11,14,29,26,969);
  textBox(50,10,156,43,21,100,0,"FULL",false);
  textBox(161,12,230,41,16,100,2,field_volts(),false);
  box(8,51,224,2);
  textBox(10,68,229,116,42,100,1,field_trip(),false);
  textBox(10,126,229,153,26,100,1,field_elapsed_full(),false);
  box(8,175,224,2);
  textBox(10,188,229,225,19,100,1,"DOUBLE ACTION: END",false);
}
void view_return_paused(){
  bitmap(11,14,29,26,1985);
  textBox(50,10,231,43,19,100,0,"RETURN",false);
  box(8,51,224,2);
  textBox(10,78,229,145,32,100,1,"PAUSED",false);
  box(8,175,224,2);
  textBox(9,187,230,224,21,100,1,"ACTION TO RESUME",false);
}
void view_north_up(){
  bitmap(13,14,31,29,256);
  textBox(54,10,142,26,16,100,0,"RETURN",false);
  textBox(54,27,142,44,16,100,0,"TO HOME",false);
  box(147,11,1,32);
  battery(159,18,188,34);
  textBox(191,14,230,39,16,99,2,field_battery(),false);
  box(8,51,224,2);
  box(107,65,1,161);
  box(117,150,115,1);
  pointerBox(14,83,100,174,direction());
  textBox(122,62,230,84,16,100,0,"NEXT BRG",false);
  textBox(117,87,231,142,63,86,1,field_next_bearing(),false);
  textBox(122,158,230,177,15,100,0,"HOME DIST",false);
  textBox(120,183,195,220,45,85,0,field_home(),false);
  textBox(199,196,231,218,23,94,0,field_unit(),false);
  textBox(12,187,102,216,17,100,1,"N UP",false);
}
void view_rec_wait(){
  bitmap(11,14,29,26,2089);
  textBox(50,10,231,43,19,100,0,"REC",false);
  box(8,51,224,2);
  textBox(10,78,229,145,32,100,1,"NO FIX",false);
  box(8,175,224,2);
  textBox(9,187,230,224,21,100,1,"WAITING FOR GPS",false);
}
void view_return_wait(){
  bitmap(11,14,29,26,1985);
  textBox(50,10,231,43,19,100,0,"RETURN",false);
  box(8,51,224,2);
  textBox(10,78,229,145,32,100,1,"NO FIX",false);
  box(8,175,224,2);
  textBox(9,187,230,224,21,100,1,"WAITING FOR GPS",false);
}
void view_ready_lost(){
  bitmap(11,14,29,26,1073);
  textBox(50,10,156,43,21,100,0,"READY",false);
  textBox(161,12,230,41,16,100,2,field_gps(),false);
  box(8,51,224,2);
  bitmap(22,94,28,33,1177);
  textBox(64,85,227,135,31,100,0,"START GPS",false);
  box(8,169,224,2);
  box(119,181,1,49);
  textBox(8,177,114,194,15,100,1,"SATELLITES",false);
  textBox(8,199,114,229,25,100,1,field_sats(),false);
  textBox(125,177,231,194,15,100,1,"ELEV",false);
  textBox(125,199,231,229,25,100,1,field_elev(),false);
}
void view_map_empty(){
  bitmap(11,14,29,26,2193);
  textBox(50,10,231,43,19,100,0,"TRAIL MAP",false);
  box(8,51,224,2);
  textBox(10,78,229,145,32,100,1,"NO TRACK",false);
  box(8,175,224,2);
  textBox(9,187,230,224,21,100,1,"START GPS",false);
}
void view_profile_empty(){
  bitmap(11,14,29,26,865);
  textBox(50,10,231,43,19,100,0,"ELEVATION",false);
  box(8,51,224,2);
  textBox(10,78,229,145,32,100,1,"NO TRACK",false);
  box(8,175,224,2);
  textBox(9,187,230,224,21,100,1,"START GPS",false);
}
void view_no_baro(){
  bitmap(11,14,29,26,865);
  textBox(50,10,231,43,19,100,0,"ELEVATION",false);
  box(8,51,224,2);
  textBox(10,78,229,145,27,100,1,"NO BAROMETER",false);
  box(8,175,224,2);
  textBox(9,187,230,224,21,100,1,"CHECK SENSOR",false);
}
void view_no_compass(){
  bitmap(14,14,38,23,669);
  textBox(65,8,138,22,14,100,0,"ASC",false);
  textBox(64,23,138,45,21,97,0,field_asc(),false);
  box(144,9,1,35);
  textBox(157,8,231,22,14,100,0,"DESC",false);
  textBox(155,23,231,45,21,97,0,field_desc(),false);
  box(8,51,224,2);
  box(157,65,1,161);
  rose();
  textBox(70,84,90,99,18,100,1,"N",false);
  textBox(70,185,90,202,18,100,1,"S",false);
  textBox(19,132,38,150,18,100,1,"W",false);
  textBox(124,132,141,150,18,100,1,"E",false);
  bitmap(185,95,22,27,784);
  textBox(163,128,231,145,14,100,1,"ELAPSED",false);
  textBox(163,148,231,179,30,87,1,field_elapsed(),false);
  textBox(36,111,125,133,17,100,1,"CHECK",false);
  textBox(38,136,122,153,15,100,1,"MAG / CAL",false);
  textBox(39,160,119,178,20,100,1,"--",false);
}
void view_map_wait(){
  bitmap(11,14,29,26,2193);
  textBox(50,10,231,43,19,100,0,"TRAIL MAP",false);
  box(8,51,224,2);
  textBox(10,78,229,145,32,100,1,"NO FIX",false);
  box(8,175,224,2);
  textBox(9,187,230,224,21,100,1,"HOLD ACTION: AUTO",false);
}
void view_return_gap(){
  bitmap(13,14,31,29,256);
  textBox(54,10,142,26,16,100,0,"RETURN",false);
  textBox(54,27,142,44,16,100,0,"TO HOME",false);
  box(147,11,1,32);
  battery(159,18,188,34);
  textBox(191,14,230,39,16,99,2,field_battery(),false);
  box(8,51,224,2);
  box(107,65,1,161);
  box(117,150,115,1);
  pointerBox(14,79,100,165,direction());
  textBox(122,62,230,84,16,100,0,isfinite(heading)?"HEADING":"NEXT BRG",false);
  textBox(117,87,231,142,63,86,1,isfinite(heading)?field_heading():field_next_bearing(),false);
  textBox(122,158,230,177,15,100,0,"HOME DIST",false);
  textBox(120,183,195,220,45,85,0,field_home(),false);
  textBox(199,196,231,218,23,94,0,field_unit(),false);
  textBox(11,175,102,195,15,100,1,isfinite(heading)?"GAP":"N UP GAP",false);
  textBox(11,197,102,221,22,100,1,field_gap_distance(),false);
}
void view_fs_error(){
  bitmap(11,14,29,26,1073);
  textBox(50,10,156,43,21,100,0,"READY",false);
  textBox(161,12,230,41,16,100,2,"FS ERR",false);
  box(8,51,224,2);
  bitmap(22,94,28,33,1177);
  textBox(64,85,227,135,31,100,0,"START GPS",false);
  box(8,169,224,2);
  box(119,181,1,49);
  textBox(8,177,114,194,15,100,1,"SATELLITES",false);
  textBox(8,199,114,229,25,100,1,field_sats(),false);
  textBox(125,177,231,194,15,100,1,"ELEV",false);
  textBox(125,199,231,229,25,100,1,field_elev(),false);
}
void view_save_failed(){
  bitmap(11,14,29,26,1445);
  textBox(50,10,231,43,22,100,0,"STOP TRACK",false);
  box(8,51,224,2);
  textBox(10,77,229,124,25,100,1,"FLASH ERROR",false);
  option(8,177,115,225,!discard);
  textBox(12,184,111,218,20,100,1,"SAVE",!discard);
  option(124,177,231,225,discard);
  textBox(128,184,227,218,20,100,1,"DELETE",discard);
}
void view_return_wait_paused(){
  bitmap(11,14,29,26,1985);
  textBox(50,10,231,43,19,100,0,"RETURN",false);
  box(8,51,224,2);
  textBox(10,78,229,145,32,100,1,"NO FIX",false);
  box(8,175,224,2);
  textBox(9,187,230,224,21,100,1,"CHECK SKY VIEW",false);
}
void view_delete_failed(){
  bitmap(11,14,29,26,1549);
  textBox(50,10,231,43,22,100,0,"DELETE?",false);
  box(8,51,224,2);
  textBox(10,77,229,124,25,100,1,"FLASH ERROR",false);
  option(8,177,115,225,!discard);
  textBox(12,184,111,218,20,100,1,"CANCEL",!discard);
  option(124,177,231,225,discard);
  textBox(128,184,227,218,20,100,1,"DELETE",discard);
}
