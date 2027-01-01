wait opening_start 25000
hold open_files 1000 START
release settle_files 6000
wait empty_file_ready 8000
hold choose_empty 1000 A
release new_game_settle 10000
wait intro_01 30000
wait intro_02 30000
wait intro_03 30000
checkpoint story_end 15000
