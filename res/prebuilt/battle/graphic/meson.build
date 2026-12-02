prebuilt_files = [
    'b_bag_gra.narc',
    'b_plist_gra.narc',
    'batt_bg.narc',
    'batt_obj.narc',
    'pl_b_plist_gra.narc',
    'pl_batt_bg.narc',
    'vs_demo_gra.narc'
]

foreach f : prebuilt_files
    if get_option('cfru') and f == 'pl_batt_bg.narc'
        nitrofs_files += custom_target('CFRU terrain backgrounds',
            input: files(f, '../../../cfru_data/terrain/BG_Electric_Terrain.png',
                '../../../cfru_data/terrain/BG_Grassy_Terrain.png', '../../../cfru_data/terrain/BG_Misty_Terrain.png',
                '../../../cfru_data/terrain/BG_Psychic_Terrain.png'),
            output: f,
            depend_files: files('../../../cfru_data/archive.py', '../../../cfru_data/animation_backgrounds.zip'),
            command: [find_program('python3'), files('../../../cfru_data/terrain.py'), '@OUTPUT@', '@INPUT@'],
        )
    else
        nitrofs_files += fs.copyfile(f)
    endif
endforeach
