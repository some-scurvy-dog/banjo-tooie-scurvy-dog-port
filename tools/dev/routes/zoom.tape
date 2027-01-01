wait title_wait 25000
hold open_files 1000 START
release settle_files 6000
wait file_ready 8000
hold choose_save1 1000 A
release load_settle 6000
await_ready village 15000
press move_out 150 STICK_Y=100
neutral brake 60
press pan 28 RIGHT_X=80
neutral settle_pan 48
press center 12 R
neutral center_wait 65
press zoom_in 44 RIGHT_Y=90
neutral zoom_in_wait 60
press far 44 RIGHT_Y=-90
neutral far_wait 60
press near 44 RIGHT_Y=90
neutral near_wait 60
press zoom 10 C_DOWN
neutral zoom_wait 72
checkpoint end 1000
