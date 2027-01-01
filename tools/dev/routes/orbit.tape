wait title_wait 25000
hold open_files 1000 START
release settle_files 6000
wait file_ready 8000
hold choose_save1 1000 A
release load_settle 6000
await_ready village 15000
press pan 30 RIGHT_X=80
neutral settle_pan 55
press opposite 28 RIGHT_X=-80
neutral settle_back 50
press center 12 R
neutral center_wait 65
press far 32 RIGHT_Y=-100
neutral far_wait 60
press near 32 RIGHT_Y=100
neutral near_wait 60
press priority 18 RIGHT_X=-90,C_RIGHT
neutral priority_wait 60
checkpoint end 1000
