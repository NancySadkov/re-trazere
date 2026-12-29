raise SystemExit('history only: maps/LEGGO.names is edited directly now; running this would overwrite it')
"""maps/agents/LEGGO_*.names -> maps/LEGGO.names: one name per address (majority vote, then PREF), canonical structs, no overlapping types."""
import glob,collections,re,os
SZ={'b':1,'sb':1,'c':1,'w':2,'sw':2,'cp':2,'d':4,'fp':4}
PREF='''rng_state room_rng_state session_random_seed heroes reagent_stock selected_hero room_state_flags current_actor_index room_entry_cell ambient_anim_frame ambient_anim_sequence
room_map_x room_map_y dungeon_level dungeon_index field_battle_flag missile_back_direction spell_node_free_list spell_node_heap_top effect_flash_count missile_count continuous_spell_count
monster_reserve current_room_id runes_known songs_known active_song backstab_flag guard_flag party_mount dead_heroes_mask game_over_countdown screen_mode_flags quest_stage monster_level
day_of_month weekday damage_popups site_shops site_reagent_stock site_node site_garrison room_templates level_room_map hero_colour_maps effect_flashes missile_spell_nodes missile_list
continuous_spell_nodes continuous_spell_params continuous_spell_list prepared_spells prepared_spell_charges room_tiles trigger_cell_map path_grid occupancy_map fixture_count room_fixtures door_count room_doors
draw_list_count item_types text_colour text_background_colour item_power_handlers item_spell_ptrs current_spell_runes tick_counter present_flags work_buffer_segment draw_target_segment background_segment
frame_counter message_timer unpac_key unpac_first unpac_second unpac_lookup visited_rooms level_map_revealed monster_actors word_list item_word_list tile_property_table steed_type site_type garrison_cap
current_site current_scene menu_state dir_dx dir_dy dir_cell_delta bit_masks_byte bit_masks_word combat_scratch room_triggers floor_items_size floor_items_db days_in_month'''.split()
REN={'ambient_anim_id':'ambient_anim_sequence','node_free_list':'spell_node_free_list','node_heap_top':'spell_node_heap_top','continuous_spell_slots':'continuous_spell_nodes','continuous_slot_params':'continuous_spell_params','furniture_count':'fixture_count','draw_sort_count':'draw_list_count','battle_strength':'monster_reserve','missile_spell_slots':'missile_spell_nodes'}
TYPE={0x34bf4:'HeroRecord[4]',0x34bf0+0x378:'MapMob[17]',0x3adb0:'ItemType[182]',0x35552:'RoomTrigger[294]',0x38766:'RoomTemplate[16]',0x1ca30:'CombatScratch'}
STR={'HeroRecord':'4','Actor':'2','MonsterStats':'4','ItemType':'4','LockedDoor':'2','CombatScratch':'3','WeaponStats':'3','MissilePayload':'5','DungeonEntry':'5','MapMob':'6','SceneHeader':'6','SceneFrameRect':'6','ActiveAnim':'6'}
OWN='''s\t0x4\tRoomObject\t\tDoor or fixture in the room | +0 b cell_xy packed (x<<4)+y | +1 b gfx displayed type, bit7 = flipped/other axis | +2 b gfx_other real/next type; doors 1 open, 2-4 plain, >=4c locked = type+4a; fixtures 36/37 plaque, 38-4b lever | +3 b state doors: low nibble 0 shut, 1-7 opening, 8 open, 9-15 closing
s\t0x8\tRoomTrigger\t\tRoom script trigger, dispatched at 3b2c | +0 b dungeon_level dungeon<<4 plus level | +1 b room room template | +2 b cell_xy packed (x<<4)+y | +3 b opcode 0-19h; bit6 one-shot, bit7 spent (list ends with a byte >=80) | +4 b[4] args
s\t0x80\tRoomTemplate\t\tFixed room of the current level | +00 b[100] tiles y*10+x | +64 w[14] objects low byte packed cell, high byte gfx, 0 ends'''.split('\n')
S={}
rec=collections.defaultdict(list); structs=[]
for f in sorted(glob.glob('maps/agents/LEGGO_*.names')):
    p=f[-7]
    for l in open(f,encoding='utf-8'):
        l=l.rstrip('\n')
        if not l or l[0]=='#': continue
        t=(l.split('\t')+['']*5)[:5]
        if t[0]=='s':
            if STR.get(t[2])==p: structs.append('\t'.join(t)); 
            continue
        o=t[1].lower(); seg,off=(o.split(':') if ':' in o else ('34bf' if t[0]=='d' else '1000',o))
        rec[int(seg,16)*16+int(off,16)].append((p,t[0],REN.get(t[2],t[2]),t[3].strip(),t[4].strip()))
structs+=OWN
for s in structs: t=s.split('\t'); S[t[2]]=int(t[1],16)
def size(ty):
    m=re.match(r'(\w+)(?:\[(\w+)\])?$',ty)
    if not m: return 0
    return (SZ.get(m[1]) or S.get(m[1],0))*(int(m[2],0) if m[2] else 1)
out={}; used={}
for k in sorted(rec):
    v=rec[k]; kinds=[x[1] for x in v]; kind='f' if 'f' in kinds else 'd' if 'd' in kinds else 'l'
    cnt=collections.Counter(x[2] for x in v); pr=[n for n in cnt if n in PREF]
    if kind=='f': name=[x[2] for x in v if x[1]=='f'][0]
    else: name=pr[0] if pr else cnt.most_common(1)[0][0]
    if name in used and used[name]!=k: name+='_%04x'%(k&0xffff)
    used[name]=k
    cs=sorted({x[4] for x in v if x[4]},key=lambda c:(c.startswith('UNSURE'),-len(c)))
    cm=cs[0] if cs else ''
    ty=TYPE.get(k) or max([x[3] for x in v if x[3]]+[''],key=lambda t:(size(t)))
    ty=ty.replace('ItemDef','ItemType').replace('Character','HeroRecord')
    out[k]=[kind,name,ty,cm]
ks=sorted(k for k in out if out[k][0]=='d'); shr=0; end=0
for i,k in enumerate(ks):
    ty=out[k][2]; n=size(ty)
    if k<end: out[k][2]=''; continue           # inside a structure array: label only
    if i+1<len(ks) and k+n>ks[i+1]:
        m=re.match(r'(\w+)\[',ty)
        if m and m[1] in SZ:
            c=(ks[i+1]-k)//SZ[m[1]]; out[k][2]='%s[%d]'%(m[1],c) if c>1 else (m[1] if c==1 else ''); shr+=1; n=c*SZ[m[1]]
        elif not m: out[k][2]=''; n=0
    end=k+n
seg=[0x5957,0x4a56,0x4176,0x34bf,0x29f4,0x1d47,0x1ca3,0x1000,0]
with open('maps/LEGGO.names','w',encoding='utf-8',newline='\n') as f:
    f.write('# Generated by tools/merge_final.py from maps/agents/. Canonical LEGGO.EXE map; kinds: s struct, f function, l label, d data\n'+'\n'.join(structs)+'\n')
    for k in sorted(out):
        kind,name,ty,cm=out[k]; s=next(x for x in seg if x*16<=k)
        f.write('%s\t%04x:%04x\t%s\t%s\t%s\n'%(kind,s,k-s*16,name,ty,cm))
print(collections.Counter(v[0] for v in out.values()),'shrunk',shr,'unsure',sum(v[3].startswith('UNSURE') for v in out.values()))
