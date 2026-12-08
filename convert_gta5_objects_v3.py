import os
import re

INPUT_FILE = "gta-v-data/ObjectList.ini"
OUTPUT_FILE = "ObjectLabel.models.txt"
HEADER = (
    "# Model id = English. A line here replaces the generated name.\n"
    "# Put this file next to ObjectLabel.asi.\n"
)

# 1. 常见 GTA 5 模型与 DLC 前缀（按长度降序排列以优先剥离完整复合前缀）
PREFIXES = [
    "m23_1_mp2023_01_g9ec_additions_", "m23_2_mp2023_02_g9ec_additions_",
    "m23_1_mp2023_01_additions_", "m23_2_mp2023_02_additions_",
    "m24_1_mp2024_01_additions_", "m24_2_mp2024_02_additions_",
    "m25_1_mp2025_01_additions_", "m25_2_mp2025_02_additions_",
    "xm3_mpchristmas3_additions_", "reh_mpsum2_additions_",
    "m24_1_prop_m24_1_carrier_", "m24_2_prop_m24_2_des_",
    "m23_1_prop_m31_", "m23_2_prop_m32_", "m24_1_prop_m41_",
    "m24_2_prop_m42_2_", "m24_2_prop_m42_", "m25_1_prop_m51_", "m25_2_prop_m52_",
    "m23_1_m231_1_", "m23_1_m231_2_", "m23_1_m231_3_",
    "m23_2_int1_m232_", "m23_2_int2_m232_", "m23_2_int3_m232_",
    "m23_2_int4_m232_", "m23_2_int5_m232_", "m23_2_int6_m232_", "m23_2_int7_m232_",
    "m24_1_int_01_m241_1_", "m24_1_int_01_m241_5_", "m24_1_int_01_m241_",
    "m24_1_int_02_m241_", "m24_1_mph_int_", "m24_1_mph_",
    "m24_2_int_01_1_", "m24_2_int_01_2_", "m24_2_int_01_3_", "m24_2_int_01_",
    "m24_2_int_02_og_", "m24_2_int_02_", "m24_2_int_03_2_", "m24_2_int_03_",
    "m25_1_int_01_", "m25_1_int_02_03_", "m25_1_int_04_", "m25_1_int_05_",
    "m25_2_int_01_", "m25_2_int_02_", "m25_2_int_03_",
    "m23_1_prop_", "m23_2_prop_", "m24_1_prop_", "m24_2_prop_", "m25_1_prop_", "m25_2_prop_",
    "m23_1_", "m23_2_", "m24_1_", "m24_2_", "m25_1_", "m25_2_",
    "gr_dlc_gr_yacht_props_", "gr_prop_gr_prop_", "gr_prop_gr_", "gr_prop_",
    "ar_prop_ar_", "ar_prop_", "as_prop_as_", "as_prop_",
    "ba_prop_battle_", "ba_prop_club_", "ba_prop_", "ba_rig_dj_01_", "ba_rig_dj_02_", "ba_rig_dj_03_", "ba_rig_dj_04_", "ba_rig_dj_",
    "bkr_prop_biker_", "bkr_prop_bkr_", "bkr_prop_clubhouse_", "bkr_prop_",
    "ch_prop_ch_", "ch_prop_casino_", "ch_prop_arcade_", "ch_prop_", "ch_des_heist3_", "ch_p_ch_", "ch_p_",
    "apa_mp_h_acc_", "apa_mp_h_stn_", "apa_mp_h_str_", "apa_mp_h_tab_", "apa_mp_h_din_", "apa_mp_h_lit_", "apa_mp_h_yacht_", "apa_mp_h_",
    "apa_mp_apa_", "apa_p_h_acc_", "apa_p_", "apa_prop_", "apa_v_ilev_", "apa_ch2_04_",
    "ex_mp_h_acc_", "ex_mp_h_", "ex_p_ex_", "ex_p_h_acc_", "ex_p_mp_", "ex_prop_ex_", "ex_prop_", "ex_office_", "ex_mapmarker_",
    "h4_mp_h_acc_", "h4_mp_h_yacht_", "h4_mp_h_", "h4_mp_apa_", "h4_prop_battle_", "h4_prop_h4_", "h4_prop_", "h4_p_h4_", "h4_p_", "h4_int_lev_", "h4_int_", "h4_des_hs4_", "h4_rig_dj_",
    "hei_heist_acc_", "hei_heist_stn_", "hei_heist_str_", "hei_heist_tab_", "hei_heist_din_", "hei_heist_lit_", "hei_heist_",
    "hei_prop_hei_", "hei_prop_heist_", "hei_prop_carrier_", "hei_prop_", "hei_p_hei_", "hei_p_", "hei_v_ilev_",
    "imp_prop_impexp_", "imp_prop_impex_", "imp_prop_", "imp_mapmarker_",
    "ind_prop_dlc_", "ind_prop_", "lr_prop_", "lr2_prop_", "lts_prop_lts_", "lts_prop_", "lts_p_", "lux_prop_", "lux_p_",
    "ng_proc_food_", "ng_proc_", "p_cs_", "p_amb_", "p_ld_", "p_v_", "p_",
    "pil_prop_", "pil_p_", "port_xr_", "proc_", "reh_prop_reh_", "reh_prop_", "reh_p_", "reh_int3_", "reh_int4_",
    "sf_mp_h_acc_", "sf_mp_h_yacht_", "sf_mp_h_", "sf_mp_apa_", "sf_prop_sf_art_", "sf_prop_sf_", "sf_prop_", "sf_p_h_acc_", "sf_p_mp_", "sf_p_sf_", "sf_p_",
    "sm_prop_smug_", "sm_prop_", "sr_prop_spec_", "sr_prop_stunt_", "sr_prop_sr_", "sr_prop_", "sr_mp_spec_races_",
    "stt_prop_stunt_", "stt_prop_track_", "stt_prop_",
    "sum_mp_h_acc_", "sum_mp_h_yacht_", "sum_mp_h_", "sum_mp_apa_", "sum_prop_ac_", "sum_prop_sum_", "sum_prop_", "sum_p_h_acc_", "sum_p_mp_", "sum_mpapyacht_",
    "tr_prop_tr_", "tr_prop_",
    "v_res_fa_", "v_res_fh_", "v_res_m_", "v_res_r_", "v_res_tre_", "v_res_tt_", "v_res_d_", "v_res_",
    "v_ret_247_", "v_ret_fh_", "v_ret_gc_", "v_ret_ml_", "v_ret_ps_", "v_ret_ta_", "v_ret_",
    "v_serv_bs_", "v_serv_ct_", "v_serv_metro_", "v_serv_",
    "v_med_cor_", "v_med_lab_", "v_med_p_", "v_med_",
    "v_ind_cf_", "v_ind_cm_", "v_ind_cs_", "v_ind_rc_", "v_ind_ss_", "v_ind_",
    "v_corp_bk_", "v_corp_cd_", "v_corp_", "v_club_roc_", "v_club_vu_", "v_club_", "v_ilev_fib_", "v_ilev_",
    "vw_prop_vw_", "vw_prop_casino_art_", "vw_prop_casino_", "vw_prop_cas_", "vw_prop_", "vw_des_vine_", "vw_p_",
    "w_ar_", "w_pi_", "w_sb_", "w_sg_", "w_sr_", "w_mg_", "w_lr_", "w_me_", "w_ex_", "w_at_", "w_am_",
    "xm_prop_x17_", "xm_prop_base_", "xm_prop_lab_", "xm_prop_", "xm_int_lev_", "xm_int_prop_", "xm_base_cia_",
    "xm3_prop_xm3_", "xm3_prop_", "xm3_int1_", "xm3_int2_xm3_", "xm3_int2_", "xm3_int3_", "xm3_int4_", "xm3_des_xm3_",
    "xs_prop_arena_", "xs_prop_ar_", "xs_prop_x18_", "xs_prop_", "xs_propint2_", "xs_propint3_", "xs_propint4_", "xs_propint5_", "xs_propintarena_", "xs_combined2_", "xs_combined_", "xs_arenalights_", "xs_terrain_", "xs3_prop_",
    "zprop_", "csx_", "prop_prop_", "prop_cs_", "prop_ld_", "prop_ic_", "prop_hx_", "prop_mk_", "prop_mp_", "prop_"
]
PREFIXES.sort(key=len, reverse=True)

# 2. 精确词与常见缩写映射字典
ABBR_MAP = {
    "acc": "Accessory", "aircon": "Air Conditioner", "armco": "Guardrail", "artwall": "Wall Art",
    "artwalll": "Large Wall Art", "artwallm": "Medium Wall Art", "artwalls": "Small Wall Art",
    "bblock": "Barrier Block", "bedrm": "Bedroom", "bgnvla": "Bougainvillea", "byard": "Boatyard",
    "bkr": "Biker", "bld": "Building", "blckjack": "Blackjack",
    "blk": "Black", "bot": "Bottle", "brdg": "Bridge", "brk": "Broken",
    "cab": "Cabinet", "ceil": "Ceiling", "champ": "Champagne",
    "chr": "Chair", "cig": "Cigarette", "cigs": "Cigarettes",
    "clsd": "Closed", "col": "Collision", "conc": "Concrete",
    "const": "Construction", "cont": "Container", "cor": "Corridor",
    "crn": "Corner", "crt": "Crate", "cs": "Cutscene",
    "dam": "Damaged", "dec": "Decoration", "det": "Detail", "din": "Dining",
    "disp": "Dispenser", "dl": "Left Door", "dr": "Right Door",
    "dyst": "Dystopian", "elec": "Electric", "elev": "Elevator",
    "em": "Emissive", "emi": "Emissive", "ent": "Entrance",
    "exec": "Executive", "exp": "Explosive", "ext": "Exterior",
    "fac": "Facility", "fib": "FIB", "fnc": "Fence",
    "fnclink": "Chain-Link Fence", "fncwood": "Wooden Fence", "frag": "Fragment",
    "frm": "Frame", "fur": "Furniture", "furn": "Furniture",
    "gar": "Garage", "gen": "Generic", "grg": "Garage",
    "hei": "Heist", "hottub": "Hot Tub", "ind": "Industrial",
    "int": "Interior", "jmp": "Jump", "kit": "Kitchen", "ktn": "Kitchen",
    "ld": "Load", "lev": "Level", "lgt": "Light", "lit": "Lit",
    "lng": "Lounge", "lob": "Lobby", "lod": "LOD", "lp": "Light Proxy",
    "lrg": "Large", "man": "Mansion", "mb": "Master Bedroom",
    "med": "Medical", "mgrv": "Mangrove", "mil": "Military",
    "misc": "Misc", "mk2": "Mk II", "mon": "Monitor",
    "mp": "Multiplayer", "msn": "Mansion", "narc": "Narcotics",
    "off": "Office", "olndr": "Oleander", "opn": "Open",
    "orn": "Ornament", "para": "Parachute", "ped": "Pedestrian",
    "pharma": "Pharmaceutical", "pic": "Picture", "pkg": "Package",
    "plaq": "Plaque", "plt": "Plant", "pod": "Podium",
    "prx": "Proxy", "pstr": "Poster", "rec": "Reception",
    "ref": "Reflection", "res": "Residential", "rf": "Roof",
    "rm": "Room", "rnd": "Round", "rub": "Rubbish",
    "scn": "Screen", "scrn": "Screen", "sec": "Security",
    "serv": "Service", "shad": "Shadow", "shlf": "Shelf",
    "sml": "Small", "snd": "Sound", "spa": "Spa", "spwn": "Spawn",
    "sr": "Smuggler", "stn": "Seating", "str": "Storage",
    "strs": "Stairs", "stt": "Stunt", "sub": "Submarine",
    "supp": "Suppressor", "tab": "Table", "tbl": "Table",
    "tech": "Technical", "term": "Terminal", "trk": "Track",
    "tro": "Trophy", "trolly": "Trolley", "tun": "Tunnel",
    "tv": "TV", "veh": "Vehicle", "vend": "Vending Machine",
    "vw": "Casino", "ware": "Warehouse", "wc": "Restroom",
    "win": "Window", "wp": "Wallpaper", "wpn": "Weapon",
    "ws": "Workshop", "xl": "Extra Large", "xxl": "Huge",
    "xs": "Extra Small", "xxs": "Tiny", "yah": "Yacht",
    "sofa2seat": "2-Seat Sofa", "sofa3seat": "3-Seat Sofa",
    "sofacorn": "Corner Sofa", "chairarm": "Armchair",
    "chairstool": "Bar Stool", "chairstrip": "Strip Chair",
    "floorlamp": "Floor Lamp", "lamptable": "Table Lamp",
    "lightpendant": "Pendant Light", "rugwooll": "Large Wool Rug",
    "rugwoolm": "Medium Wool Rug", "rugwools": "Small Wool Rug",
    "avunitl": "Large AV Unit", "avunitm": "Medium AV Unit", "avunits": "Small AV Unit",
    "sideboardl": "Large Sideboard", "sideboardm": "Medium Sideboard", "sideboards": "Small Sideboard",
    "shelffloorm": "Medium Floor Shelf", "shelffreel": "Free Standing Shelf", "shelfwallm": "Medium Wall Shelf",
    "raygun": "Up-n-Atomizer Ray Gun", "ammu": "Ammunition",
    "xmastree": "Christmas Tree", "binbag": "Trash Bag",
    "ceramic": "Ceramic", "hatch": "Hatch", "barge": "Barge",
    "logo": "Logo", "police": "Police", "carrier": "Carrier",
    "vice": "Vice", "garbage": "Garbage", "orifice": "Orifice",
    "cablemesh": "Cable Mesh", "cuffs": "Handcuffs", "elecbox": "Electrical Box",
    "impexp": "Import Export", "inttruck": "Truck", "lflts": "Lights",
    "mapmarker": "Map Marker", "mpapyacht": "Yacht", "openbag": "Open Bag",
    "pistolmk": "Pistol Mk II", "pjack": "Pump Jack", "qub3d": "QUB3D",
    "rsply": "Resupply", "rvrbldr": "Boulder", "scafold": "Scaffold",
    "scaffold": "Scaffold", "smgmk": "SMG Mk II", "sprklr": "Sprinkler",
    "stepl": "Stepladder", "trvlr": "Traveler", "turnstyle": "Turnstile",
    "turnstile": "Turnstile", "vinegrapes": "Vine Grapes", "wboard": "Whiteboard",
    "carrmp": "Carrier", "esdoor": "Door"
}

SKIP_WORDS = {
    "lod", "slod", "proxy", "dummy", "mesh", "frag", "frg", "fragment",
    "amo", "thvy", "hvstd", "col", "collision", "em", "emi", "emissive",
    "det", "detail", "shad", "shadow", "root", "cs", "cutscene", "mp",
    "multiplayer", "prop", "dlc", "bit", "gen", "generic", "load",
}

# 3. 完整保护词表（防止长单词内部被错误切分）
PROTECTED_WORDS = {
    "ceramic", "hatch", "hatches", "barge", "logo", "police", "carrier",
    "vice", "garbage", "orifice", "scarab", "canister", "canopy", "candy",
    "candle", "candles", "cannon", "canoe", "analogue", "decanter", "planter",
    "cartridge", "scanner", "channel", "mechanic", "bicycle", "motorcycle",
    "helicopter", "parachute", "barricade", "arcade", "cabinet", "cabinets",
    "battery", "barrier", "barriers", "barrel", "barrels", "camera", "cameras",
    "carcass", "carpet", "carpets", "carton", "cart", "carts", "card", "cards",
    "cardboard", "guitar", "guitars", "mortar", "tarpaulin", "target", "targets",
    "dart", "darts", "part", "parts", "party", "apartment", "partition",
    "curtain", "curtains", "fountain", "mountain", "captain", "certain",
    "pendant", "servant", "hydrant", "implant", "plant", "plants", "planted",
    "elephant", "merchant", "sergeant", "instant", "distant", "constant",
    "cigarette", "cigarettes", "toilet", "toilets", "wallet", "wallets",
    "pallet", "pallets", "mallet", "bullet", "bullets", "ticket", "tickets",
    "bucket", "buckets", "jacket", "jackets", "pocket", "pockets", "rocket",
    "rockets", "socket", "sockets", "bracket", "blanket", "market", "basket",
    "casket", "gasket", "musket", "trinket", "turret", "ferret", "secret",
    "concrete", "discrete", "athlete", "complete", "delete", "obsolete",
    "satellite", "dynamite", "granite", "infinite", "opposite", "favorite",
    "website", "parasite", "thermite", "ignite", "unite", "invite", "white",
    "lights", "doors", "crates", "tables", "chairs", "windows", "walls",
    "floors", "stairs", "steps", "pipes", "wires", "cables", "tubes",
    "boxes", "bottles", "glasses", "plates", "bowls", "cups", "cans",
    "bags", "sacks", "packs", "racks", "stacks", "tracks", "blocks",
    "rocks", "stones", "bricks", "planks", "boards", "panels", "tiles",
    "signs", "posters", "paintings", "pictures", "frames", "mirrors",
    "lamps", "screens", "monitors", "speakers", "buttons", "switches",
    "levers", "wheels", "tyres", "tires", "seats", "beds", "sofas",
    "stools", "desks", "shelves", "lockers", "safes", "vaults", "gates",
    "fences", "pillars", "columns", "beams", "girders", "rails", "railings",
    "shutters", "blinds", "towels", "clothes", "shoes", "boots", "hats",
    "helmets", "masks", "gloves", "guns", "rifles", "pistols", "weapons",
    "bombs", "mines", "grenades", "missiles", "shells", "bullets", "keys",
    "coins", "bills", "notes", "books", "papers", "files", "folders",
    "tools", "hammers", "wrenches", "pliers", "drills", "saws", "knives",
    "trees", "bushes", "plants", "flowers", "leaves", "weeds", "crops",
    "fruits", "apples", "oranges", "bananas", "grapes", "lemons", "limes"
}

# 4. 复合词拆分词典（仅针对确实粘连的词组）
COMPOUND_WORDS = {
    "coffeemachine": "Coffee Machine", "fruitbowl": "Fruit Bowl",
    "beerfridge": "Beer Fridge", "barfridge": "Bar Fridge",
    "cameradrone": "Camera Drone", "djdeck": "DJ Deck",
    "smokemachine": "Smoke Machine", "barstool": "Bar Stool",
    "wineglass": "Wine Glass", "shotglass": "Shot Glass",
    "champagneflute": "Champagne Flute", "coffeetable": "Coffee Table",
    "sidetable": "Side Table", "diningtable": "Dining Table",
    "diningchair": "Dining Chair", "easychair": "Easy Chair",
    "officechair": "Office Chair", "officedesk": "Office Desk",
    "desklamp": "Desk Lamp", "floorlamp": "Floor Lamp",
    "tablelamp": "Table Lamp", "walllamp": "Wall Lamp",
    "ceilinglamp": "Ceiling Lamp", "pendantlight": "Pendant Light",
    "spotlight": "Spotlight", "worklight": "Work Light",
    "streetlight": "Street Light", "streetlights": "Street Light", "walllight": "Wall Light",
    "ceilinglight": "Ceiling Light", "taillight": "Taillight",
    "headlight": "Headlight", "floodlight": "Floodlight",
    "neonlight": "Neon Light", "skylight": "Skylight",
    "flashlight": "Flashlight", "searchlight": "Searchlight",
    "roadcone": "Road Cone", "trafficcone": "Traffic Cone",
    "trashbin": "Trash Bin", "wastebin": "Waste Bin",
    "recyclebin": "Recycle Bin", "rubbishbin": "Rubbish Bin",
    "trashcan": "Trash Can", "garbagecan": "Garbage Can",
    "firehydrant": "Fire Hydrant", "fireextinguisher": "Fire Extinguisher",
    "gaspump": "Gas Pump", "fuelpump": "Fuel Pump",
    "vendingmachine": "Vending Machine", "slotmachine": "Slot Machine",
    "arcademachine": "Arcade Machine", "washingmachine": "Washing Machine",
    "sewingmachine": "Sewing Machine", "pinballmachine": "Pinball Machine",
    "phonebox": "Phone Box", "postbox": "Post Box", "mailbox": "Mailbox",
    "fusebox": "Fuse Box", "electricbox": "Electrical Box",
    "powerbox": "Power Box", "junctionbox": "Junction Box",
    "toolbox": "Tool Box", "toolchest": "Tool Chest",
    "ammo": "Ammo", "ammobox": "Ammo Box", "ammocrate": "Ammo Crate",
    "woodencrate": "Wooden Crate", "metalcrate": "Metal Crate",
    "plasticcrate": "Plastic Crate", "weaponcrate": "Weapon Crate",
    "supplycrate": "Supply Crate", "cargocrate": "Cargo Crate",
    "picnictable": "Picnic Table", "pooltable": "Pool Table",
    "pokertable": "Poker Table", "roulettetable": "Roulette Table",
    "blackjacktable": "Blackjack Table", "tennistable": "Tennis Table",
    "pingpongtable": "Ping Pong Table", "airhockeytable": "Air Hockey Table",
    "foosballtable": "Foosball Table", "operatingtable": "Operating Table",
    "bedsidetable": "Bedside Table", "consoletable": "Console Table",
    "tvstand": "TV Stand", "tvcabinet": "TV Cabinet",
    "filecabinet": "File Cabinet", "filingcabinet": "Filing Cabinet",
    "medicinecabinet": "Medicine Cabinet", "displaycabinet": "Display Cabinet",
    "gunlocker": "Gun Locker", "weaponlocker": "Weapon Locker",
    "storagelocker": "Storage Locker", "gunsafe": "Gun Safe",
    "wallsafe": "Wall Safe", "vaultdoor": "Vault Door",
    "garagedoor": "Garage Door", "slidingdoor": "Sliding Door",
    "revolvingdoor": "Revolving Door", "rollerdoor": "Roller Door",
    "shutterdoor": "Shutter Door", "securitydoor": "Security Door",
    "glassdoor": "Glass Door", "glassfix": "Glass", "woodendoor": "Wooden Door",
    "metaldoor": "Metal Door", "celldoor": "Cell Door",
    "elevator": "Elevator", "elevatordoor": "Elevator Door",
    "liftdoor": "Lift Door", "trapdoor": "Trapdoor",
    "bunkerdoor": "Bunker Door", "hangardoor": "Hangar Door",
    "hangerdoor": "Hangar Door", "airlockdoor": "Airlock Door",
    "watercooler": "Water Cooler", "waterbottle": "Water Bottle",
    "beerbottle": "Beer Bottle", "winebottle": "Wine Bottle",
    "whiskeybottle": "Whiskey Bottle", "sodacan": "Soda Can",
    "beercan": "Beer Can", "spraycan": "Spray Can",
    "paintcan": "Paint Can", "oilcan": "Oil Can",
    "jerrycan": "Jerrycan", "gascan": "Gas Can",
    "coffeecup": "Coffee Cup", "papercup": "Paper Cup",
    "plasticcup": "Plastic Cup", "sodacup": "Soda Cup",
    "icebucket": "Ice Bucket", "mopbucket": "Mop Bucket",
    "cashpile": "Cash Pile", "cashstack": "Cash Stack",
    "cashroll": "Cash Roll", "cashtrolley": "Cash Trolley",
    "cashtrolly": "Cash Trolley", "goldbar": "Gold Bar",
    "goldtrolley": "Gold Trolley", "goldtrolly": "Gold Trolley",
    "moneybag": "Money Bag", "duffelbag": "Duffel Bag",
    "dufflebag": "Duffel Bag", "gymbag": "Gym Bag",
    "sportsbag": "Sports Bag", "golfbag": "Golf Bag",
    "shoppingbag": "Shopping Bag", "paperbag": "Paper Bag",
    "plasticbag": "Plastic Bag", "bodybag": "Body Bag",
    "sleepingbag": "Sleeping Bag", "punchingbag": "Punching Bag",
    "sandbag": "Sandbag", "airbag": "Airbag",
    "briefcase": "Briefcase", "suitcase": "Suitcase",
    "guncase": "Gun Case", "guitarcase": "Guitar Case",
    "laptop": "Laptop", "desktop": "Desktop",
    "keyboard": "Keyboard", "mousepad": "Mousepad",
    "flatscreen": "Flat Screen", "greenscreen": "Green Screen",
    "touchscreen": "Touchscreen", "videowall": "Video Wall",
    "whiteboard": "Whiteboard", "blackboard": "Blackboard",
    "chalkboard": "Chalkboard", "clipboard": "Clipboard",
    "corkboard": "Corkboard", "pinboard": "Pinboard",
    "noticeboard": "Notice Board", "dartboard": "Dartboard",
    "billboard": "Billboard", "scoreboard": "Scoreboard",
    "surfboard": "Surfboard", "skateboard": "Skateboard",
    "snowboard": "Snowboard", "boogieboard": "Boogie Board",
    "ironingboard": "Ironing Board", "cuttingboard": "Cutting Board",
    "choppingboard": "Chopping Board", "motherboard": "Motherboard",
    "circuitboard": "Circuit Board", "switchboard": "Switchboard",
    "dashboard": "Dashboard", "sideboard": "Sideboard",
    "headboard": "Headboard", "footboard": "Footboard",
    "cupboard": "Cupboard", "wardrobe": "Wardrobe",
    "bookcase": "Bookcase", "bookshelf": "Bookshelf",
    "wallart": "Wall Art", "blueprint": "Blueprint",
    "footprints": "Footprints", "fingerprint": "Fingerprint",
    "keycard": "Keycard", "swipecard": "Swipe Card",
    "creditcard": "Credit Card", "businesscard": "Business Card",
    "idcard": "ID Card", "playingcard": "Playing Card",
    "postcard": "Postcard", "birthdaycard": "Birthday Card",
    "keypad": "Keypad", "notepad": "Notepad",
    "notebook": "Notebook", "sketchbook": "Sketchbook",
    "comicbook": "Comic Book", "textbook": "Textbook",
    "phonebook": "Phonebook", "scrapbook": "Scrapbook",
    "headphones": "Headphones", "earphones": "Earphones",
    "microphone": "Microphone", "megaphone": "Megaphone",
    "telephone": "Telephone", "payphone": "Payphone",
    "smartphone": "Smartphone", "cellphone": "Cellphone",
    "walkietalkie": "Walkie-Talkie", "boombox": "Boombox",
    "jukebox": "Jukebox", "turntable": "Turntable",
    "subwoofer": "Subwoofer", "loudspeaker": "Loudspeaker",
    "aircon": "Air Conditioner", "airconditioner": "Air Conditioner",
    "radiator": "Radiator", "heater": "Heater",
    "ceilingfan": "Ceiling Fan", "deskfan": "Desk Fan",
    "floorfan": "Floor Fan", "standingfan": "Standing Fan",
    "extractorfan": "Extractor Fan", "ventilation": "Ventilation",
    "airvent": "Air Vent", "manhole": "Manhole",
    "drainpipe": "Drainpipe", "waterpipe": "Water Pipe",
    "gaspipe": "Gas Pipe", "exhaustpipe": "Exhaust Pipe",
    "fireescape": "Fire Escape", "staircase": "Staircase",
    "escalator": "Escalator", "handrail": "Handrail",
    "guardrail": "Guardrail", "crashbarrier": "Crash Barrier",
    "roadblock": "Roadblock", "speedbump": "Speed Bump",
    "bollard": "Bollard", "lamppost": "Lamppost",
    "lightpole": "Light Pole", "utilitypole": "Utility Pole",
    "telegraphpole": "Telegraph Pole", "flagpole": "Flagpole",
    "signpost": "Signpost", "roadsign": "Road Sign",
    "streetsign": "Street Sign", "stopsign": "Stop Sign",
    "trafficlight": "Traffic Light", "parkingmeter": "Parking Meter",
    "ticketmachine": "Ticket Machine", "cashregister": "Cash Register",
    "shoppingcart": "Shopping Cart", "shoppingtrolley": "Shopping Trolley",
    "luggagecart": "Luggage Cart", "handtruck": "Hand Truck",
    "sacktruck": "Sack Truck", "pallettruck": "Pallet Truck",
    "forklift": "Forklift", "bulldozer": "Bulldozer",
    "excavator": "Excavator", "wheelbarrow": "Wheelbarrow",
    "lawnmower": "Lawnmower", "leafblower": "Leaf Blower",
    "chainsaw": "Chainsaw", "circularsaw": "Circular Saw",
    "bandsaw": "Bandsaw", "hacksaw": "Hacksaw",
    "handsaw": "Handsaw", "tablesaw": "Table Saw",
    "sledgehammer": "Sledgehammer", "jackhammer": "Jackhammer",
    "screwdriver": "Screwdriver", "powerdrill": "Power Drill",
    "impactdriver": "Impact Driver", "anglegrinder": "Angle Grinder",
    "benchgrinder": "Bench Grinder", "blowtorch": "Blowtorch",
    "solderingiron": "Soldering Iron", "weldingmask": "Welding Mask",
    "hardhat": "Hard Hat", "safetyglasses": "Safety Glasses",
    "gasmask": "Gas Mask", "skimask": "Ski Mask",
    "nightvision": "Night Vision", "binoculars": "Binoculars",
    "telescope": "Telescope", "microscope": "Microscope",
    "stethoscope": "Stethoscope", "wheelchair": "Wheelchair",
    "stretcher": "Stretcher", "firstaid": "First Aid",
    "medkit": "Medkit", "pillbottle": "Pill Bottle",
    "ashtray": "Ashtray", "cigarbox": "Cigar Box",
    "cigarettepack": "Cigarette Pack", "matchbox": "Matchbox",
    "lighter": "Lighter", "candleholder": "Candle Holder",
    "chandelier": "Chandelier", "lampshade": "Lampshade",
    "flowerpot": "Flowerpot", "plantpot": "Plant Pot",
    "wateringcan": "Watering Can", "birdbath": "Birdbath",
    "birdhouse": "Birdhouse", "doghouse": "Doghouse",
    "dogbowl": "Dog Bowl", "fishtank": "Fish Tank",
    "aquarium": "Aquarium", "palmtree": "Palm Tree",
    "pinetree": "Pine Tree", "oaktree": "Oak Tree",
    "christmas": "Christmas", "snowman": "Snowman",
    "gravestone": "Gravestone", "tombstone": "Tombstone",
    "headstone": "Headstone", "scarecrow": "Scarecrow",
    "windmill": "Windmill", "watertower": "Water Tower",
    "radiomast": "Radio Mast", "satellitedish": "Satellite Dish",
    "solarpanel": "Solar Panel", "windturbine": "Wind Turbine",
    "generator": "Generator", "transformer": "Transformer",
    "compressor": "Compressor", "aircompressor": "Air Compressor",
    "pressurewasher": "Pressure Washer", "vacuumcleaner": "Vacuum Cleaner",
    "toaster": "Toaster", "microwave": "Microwave",
    "blender": "Blender", "juicer": "Juicer",
    "kettle": "Kettle", "teapot": "Teapot",
    "fryingpan": "Frying Pan", "saucepan": "Saucepan",
    "cookingpot": "Cooking Pot", "cuttingknife": "Cutting Knife",
    "butcherknife": "Butcher Knife", "pocketknife": "Pocket Knife",
    "switchblade": "Switchblade", "battleaxe": "Battle Axe",
    "fireaxe": "Fire Axe", "pickaxe": "Pickaxe",
    "crowbar": "Crowbar", "nightstick": "Nightstick",
    "baseballbat": "Baseball Bat", "golfclub": "Golf Club",
    "poolcue": "Pool Cue", "tennisracket": "Tennis Racket",
    "basketball": "Basketball", "football": "Football",
    "soccerball": "Soccer Ball", "baseball": "Baseball",
    "golfball": "Golf Ball", "tennisball": "Tennis Ball",
    "bowlingball": "Bowling Ball", "bowlingpin": "Bowling Pin",
    "dumbell": "Dumbbell", "dumbbell": "Dumbbell",
    "barbell": "Barbell", "kettlebell": "Kettlebell",
    "treadmill": "Treadmill", "exercisebike": "Exercise Bike",
    "punchbag": "Punching Bag", "yogamat": "Yoga Mat",
    "lifejacket": "Life Jacket", "lifebuoy": "Lifebuoy",
    "lifering": "Life Ring", "rowboat": "Rowboat",
    "speedboat": "Speedboat", "sailboat": "Sailboat",
    "lifeboat": "Lifeboat", "jetski": "Jet Ski",
    "shipwreck": "Shipwreck", "cargoship": "Cargo Ship",
    "airship": "Airship", "airplane": "Airplane",
    "seaplane": "Seaplane", "biplane": "Biplane",
    "helipad": "Helipad", "runway": "Runway",
    "hangar": "Hangar", "controltower": "Control Tower",
    "cockpit": "Cockpit", "fuselage": "Fuselage",
    "propeller": "Propeller", "landinggear": "Landing Gear",
    "ejectorseat": "Ejector Seat", "carseat": "Car Seat",
    "carbattery": "Car Battery", "carengine": "Car Engine",
    "cardoor": "Car Door", "carhood": "Car Hood",
    "cartrunk": "Car Trunk", "carwheel": "Car Wheel",
    "steeringwheel": "Steering Wheel", "gearbox": "Gearbox",
    "spoiler": "Spoiler", "bumper": "Bumper",
    "exhaust": "Exhaust", "muffler": "Muffler",
    "licenseplate": "License Plate", "numberplate": "Number Plate",
    "roadbarrier": "Road Barrier", "concretebarrier": "Concrete Barrier",
    "plasticbarrier": "Plastic Barrier", "waterbarrier": "Water Barrier",
    "chainlink": "Chainlink", "barbedwire": "Barbed Wire",
    "razorwire": "Razor Wire", "electricfence": "Electric Fence",
    "woodenfence": "Wooden Fence", "metalfence": "Metal Fence",
    "stonewall": "Stone Wall", "brickwall": "Brick Wall",
    "concretewall": "Concrete Wall", "glasswall": "Glass Wall",
    "retainingwall": "Retaining Wall", "wallpaper": "Wallpaper",
    "floorboards": "Floorboards", "carpet": "Carpet",
    "doormat": "Doormat", "bathmat": "Bathmat",
    "bathtub": "Bathtub", "showerhead": "Showerhead",
    "showerdoor": "Shower Door", "showercurtain": "Shower Curtain",
    "toiletpaper": "Toilet Paper", "toiletroll": "Toilet Roll",
    "toiletbrush": "Toilet Brush", "soapdispenser": "Soap Dispenser",
    "handdryer": "Hand Dryer", "papertowel": "Paper Towel",
    "towelrack": "Towel Rack", "towelrail": "Towel Rail",
    "laundrybasket": "Laundry Basket", "clothesrack": "Clothes Rack",
    "coathanger": "Coat Hanger", "coatrack": "Coat Rack",
    "shoerack": "Shoe Rack", "umbrellastand": "Umbrella Stand",
    "bikerack": "Bike Rack", "gunrack": "Gun Rack",
    "winerack": "Wine Rack", "spicerack": "Spice Rack",
    "serverrack": "Server Rack", "mainframe": "Mainframe",
    "harddrive": "Hard Drive", "flashdrive": "Flash Drive",
    "usbdrive": "USB Drive", "memorycard": "Memory Card",
    "graphicscard": "Graphics Card",
    "powersupply": "Power Supply", "powercord": "Power Cord",
    "extensioncord": "Extension Cord", "powerstrip": "Power Strip",
    "walloutlet": "Wall Outlet", "lightswitch": "Light Switch",
    "circuitbreaker": "Circuit Breaker", "controlpanel": "Control Panel",
    "securitypanel": "Security Panel", "securitycamera": "Security Camera",
    "cctv": "Security Camera", "metaldetector": "Metal Detector",
    "smokealarm": "Smoke Alarm", "firedetector": "Fire Detector",
    "firealarm": "Fire Alarm", "sprinkler": "Sprinkler",
    "handcuffs": "Handcuffs", "zipties": "Zip Ties",
    "ducttape": "Duct Tape", "gaffertape": "Gaffer Tape",
    "maskingtape": "Masking Tape", "cautiontape": "Caution Tape",
    "policetape": "Police Tape", "crimescene": "Crime Scene",
    "bodyoutline": "Body Outline", "evidence": "Evidence",
    "assaultrifle": "Assault Rifle", "carbinerifle": "Carbine Rifle",
    "sniperrifle": "Sniper Rifle", "marksmanrifle": "Marksman Rifle",
    "bullpuprifle": "Bullpup Rifle", "heavyrifle": "Heavy Rifle",
    "battlerifle": "Battle Rifle", "precisionrifle": "Precision Rifle",
    "pumpshotgun": "Pump Shotgun", "sawnoff": "Sawed-Off Shotgun",
    "assaultshotgun": "Assault Shotgun", "bullpupshotgun": "Bullpup Shotgun",
    "heavyshotgun": "Heavy Shotgun", "doublebarrel": "Double Barrel Shotgun",
    "combatmg": "Combat MG", "minigun": "Minigun",
    "railgun": "Railgun", "stungun": "Stun Gun",
    "flaregun": "Flare Gun", "nailgun": "Nail Gun",
    "spraygun": "Spray Gun", "tattoogun": "Tattoo Gun",
    "microsmg": "Micro SMG", "assaultsmg": "Assault SMG",
    "compactsmg": "Compact SMG", "minismg": "Mini SMG",
    "appistol": "AP Pistol", "combatpistol": "Combat Pistol",
    "heavypistol": "Heavy Pistol", "vintagepistol": "Vintage Pistol",
    "snspistol": "SNS Pistol", "ceramicpistol": "Ceramic Pistol",
    "heavyrevolver": "Heavy Revolver", "revolver": "Revolver",
    "grenadelauncher": "Grenade Launcher", "rocketlauncher": "Rocket Launcher",
    "hominglauncher": "Homing Launcher", "compactgl": "Compact Grenade Launcher",
    "compactml": "Compact Missile Launcher", "pipebomb": "Pipe Bomb",
    "stickybomb": "Sticky Bomb", "proximitymine": "Proximity Mine",
    "landmine": "Landmine", "antitankmine": "Anti-Tank Mine",
    "teargas": "Tear Gas", "smokegrenade": "Smoke Grenade",
    "fraggrenade": "Frag Grenade", "flashbang": "Flashbang",
    "molotov": "Molotov", "brassknuckles": "Brass Knuckles",
    "knuckle": "Knuckle Duster", "machete": "Machete",
    "machette": "Machete", "hatchet": "Hatchet",
    "stonehatchet": "Stone Hatchet", "battleaxe": "Battle Axe",
    "crowbar": "Crowbar", "nightstick": "Nightstick",
    "dagger": "Dagger",
    "knife": "Knife", "bowieknife": "Bowie Knife",
    "suppressor": "Suppressor", "silencer": "Silencer",
    "foregrip": "Foregrip", "afgrip": "Foregrip",
    "extendedclip": "Extended Clip", "drummag": "Drum Magazine",
    "boxmag": "Box Magazine", "holographicsight": "Holographic Sight",
    "thermalscope": "Thermal Scope", "nightvisionscope": "Night Vision Scope",
    "luckywheel": "Lucky Wheel",
    "chiptray": "Chip Tray", "pokerchips": "Poker Chips",
    "3cardpoker": "3 Card Poker", "blackjack": "Blackjack",
    "roulette": "Roulette", "clawmachine": "Claw Machine"
}

# 5. 安全词根拆分表（仅包含不易误伤普通单词的清晰词根）
SAFE_SEGMENTS = sorted([
    "coffee", "machine", "fruit", "bowl", "beer", "fridge", "camera", "drone",
    "smoke", "bar", "stool", "wine", "glass", "shot", "champagne", "flute",
    "table", "side", "dining", "chair", "easy", "office", "desk", "lamp",
    "floor", "wall", "ceiling", "pendant", "spot", "work", "street", "tail",
    "head", "flood", "neon", "sky", "flash", "search", "road", "cone",
    "traffic", "trash", "bin", "waste", "recycle", "rubbish", "fire", "hydrant",
    "extinguisher", "gas", "pump", "fuel", "vending", "slot", "arcade",
    "washing", "sewing", "pinball", "phone", "post", "mail", "fuse",
    "electric", "power", "junction", "tool", "chest", "ammo", "crate",
    "wooden", "metal", "plastic", "weapon", "supply", "cargo", "picnic",
    "pool", "poker", "roulette", "blackjack", "tennis", "hockey", "foosball",
    "operating", "bedside", "console", "stand", "cabinet", "file", "filing",
    "medicine", "display", "gun", "locker", "storage", "safe", "vault",
    "door", "garage", "sliding", "revolving", "roller", "shutter", "security",
    "cell", "elevator", "lift", "trap", "bunker", "hangar", "hanger",
    "airlock", "water", "cooler", "bottle", "whiskey", "soda", "can",
    "spray", "paint", "oil", "jerry", "cup", "paper", "ice", "bucket",
    "mop", "cash", "pile", "stack", "roll", "trolley", "trolly", "gold",
    "money", "bag", "duffel", "duffle", "gym", "sports", "golf", "shopping",
    "body", "sleeping", "punching", "sand", "air", "brief", "case", "suit",
    "guitar", "lap", "top", "screen", "flat", "green", "touch", "video",
    "white", "black", "chalk", "clip", "cork", "pin", "notice", "dart",
    "bill", "score", "surf", "skate", "snow", "boogie", "ironing", "cutting",
    "chopping", "mother", "circuit", "switch", "dash", "foot",
    "ward", "robe", "book", "shelf", "art", "blue", "print", "finger",
    "key", "card", "swipe", "credit", "business", "playing", "pad", "note",
    "sketch", "comic", "text", "scrap", "ear", "micro", "mega", "tele",
    "pay", "smart", "walkie", "talkie", "boom", "juke", "turn", "loud",
    "speaker", "radiator", "heater", "fan", "vent", "man", "hole", "drain",
    "pipe", "exhaust", "escape", "stair", "hand", "rail", "guard", "crash",
    "barrier", "block", "speed", "bump", "pole", "utility", "telegraph",
    "flag", "sign", "stop", "light", "parking", "meter", "ticket", "register",
    "cart", "truck", "pallet", "fork", "wheel", "barrow", "lawn", "mower",
    "leaf", "blower", "chain", "saw", "band", "hack", "sledge", "hammer",
    "jack", "screw", "driver", "drill", "impact", "angle", "grinder", "bench",
    "blow", "torch", "welding", "mask", "hard", "hat", "safety", "glasses",
    "ski", "night", "vision", "scope", "tank", "fish", "palm",
    "pine", "oak", "tree", "grave", "stone", "tomb", "scare", "crow",
    "wind", "mill", "tower", "radio", "mast", "satellite", "dish", "solar",
    "panel", "turbine", "generator", "compressor", "washer", "vacuum",
    "toaster", "wave", "blender", "juicer", "kettle", "pot", "pan", "knife",
    "axe", "pick", "stick", "base", "ball", "club", "cue", "racket",
    "basket", "soccer", "bowling", "bell", "mat", "life", "jacket", "ring",
    "row", "boat", "ship", "wreck", "plane", "sea", "run", "way", "wing",
    "seat", "car", "battery", "engine", "hood", "trunk", "steering", "gear",
    "box", "bumper", "muffler", "license", "plate", "number", "concrete",
    "link", "barbed", "wire", "razor", "fence", "brick", "carpet", "bath",
    "tub", "shower", "brush", "soap", "dispenser", "dryer", "towel", "rack",
    "laundry", "clothes", "coat", "shoe", "umbrella", "spice",
    "server", "drive", "flash", "usb", "memory", "graphics", "cord", "strip",
    "outlet", "breaker", "control", "detector", "alarm", "sprinkler",
    "cuffs", "zip", "ties", "duct", "tape", "gaffer", "masking", "caution",
    "police", "crime", "scene", "evidence", "assault", "rifle", "carbine",
    "sniper", "marksman", "bullpup", "heavy", "battle", "precision", "pump",
    "shotgun", "combat", "mini", "stun", "flare", "nail", "smg", "pistol",
    "vintage", "revolver", "grenade", "launcher", "rocket", "homing", "bomb",
    "mine", "tear", "frag", "dagger", "sword", "blade", "suppressor",
    "silencer", "grip", "clip", "drum", "mag", "sight", "thermal", "lucky",
    "chip", "tray", "claw", "house", "room", "hall", "lobby",
    "kitchen", "bedroom", "bathroom", "restroom", "corridor", "tunnel",
    "bridge", "ramp", "jump", "loop", "tube", "track", "gate", "arch",
    "pillar", "column", "beam", "girder", "roof", "window", "mirror",
    "curtain", "blind", "rug", "sofa", "couch", "bed", "pillow", "blanket",
    "mattress", "cushion", "ottoman", "bench", "drawer",
    "wardrobe", "dresser", "vanity", "sink", "faucet", "toilet", "urinal",
    "vase", "flower", "plant", "bush", "fern", "cactus", "ivy", "grass",
    "weed", "rock", "boulder", "pebble", "sand", "dirt", "mud", "snow",
    "puddle", "pond", "fountain", "statue", "sculpture",
    "bust", "trophy", "plaque", "medal", "award", "painting", "picture",
    "photo", "poster", "frame", "clock", "watch", "necklace",
    "bracelet", "diamond", "jewel", "crown", "purse", "wallet",
    "backpack", "holster", "belt", "shirt", "pants", "jeans", "dress",
    "skirt", "boot", "cap", "helmet", "goggles",
    "jar", "mug", "dish",
    "fork", "spoon", "ladle", "whisk", "spatula",
    "bread", "burger", "pizza", "taco", "donut", "cake", "cookie", "candy",
    "apple", "banana", "orange", "grape", "lemon", "lime", "pineapple",
    "steak", "meat", "chicken", "egg", "milk", "tea",
    "juice", "rum", "vodka", "tequila",
    "cigar", "cigarette", "bong", "pill", "syringe", "bandage",
    "crutch", "tablet", "computer", "monitor", "tv",
    "remote", "controller", "cable", "plug",
    "button", "lever", "gauge", "scanner", "radar",
    "sonar", "beacon", "antenna", "robot", "turret", "missile",
    "torpedo", "anchor", "buoy", "cylinder", "container", "trailer", "wagon", "crane",
    "hoist", "winch", "pulley", "hook", "rope", "strap", "net",
    "tarp", "sheet", "cloth", "rag", "sponge", "broom",
    "shovel", "spade", "rake", "hoe", "wrench", "spanner",
    "pliers", "scissors", "scalpel", "needle", "pen", "pencil",
    "roller", "magazine", "newspaper", "map", "folder", "binder",
    "envelope", "letter", "stamp", "coin", "silver"
], key=len, reverse=True)

# Extra pieces a glued token may be cut into. The value is the label, so a
# short model code can become the real word.
SEGMENT_LABELS = {
    "hose": "Hose", "reel": "Reel", "freight": "Freight", "plywood": "Plywood",
    "stud": "Stud", "heist": "Heist", "record": "Record", "records": "Records",
    "jacket": "Jacket", "jackets": "Jackets", "high": "High", "viz": "Vis",
    "bank": "Bank", "chicken": "Chicken", "crates": "Crates", "wicker": "Wicker",
    "soap": "Soap", "dispenser": "Dispenser", "dressing": "Dressing",
    "barricade": "Barricade", "urban": "Urban", "weed": "Weed", "weeds": "Weeds",
    "decal": "Decal", "screw": "Screw", "driver": "Driver", "portable": "Portable",
    "traffic": "Traffic", "divider": "Divider", "grave": "Grave", "yard": "Yard",
    "laundry": "Laundry", "overall": "Overall", "headphones": "Headphones",
    "exercise": "Exercise", "whiskey": "Whiskey", "quarter": "Quarter",
    "pile": "Pile", "sleeper": "Sleeper", "sleepers": "Sleepers",
    "conveyor": "Conveyor", "belt": "Belt", "diagnostic": "Diagnostic",
    "station": "Station", "scattered": "Scattered", "eviction": "Eviction",
    "notice": "Notice", "penthouse": "Penthouse", "arrow": "Arrow",
    "marking": "Marking", "chest": "Chest", "chests": "Chests", "closed": "Closed",
    "open": "Open", "front": "Front", "short": "Short", "closet": "Closet",
    "padded": "Padded", "zimmer": "Zimmer", "autopsy": "Autopsy",
    "filing": "Filing", "latex": "Latex", "glove": "Glove", "gloves": "Gloves",
    "isolator": "Isolator", "narrow": "Narrow", "central": "Central",
    "keyboard": "Keyboard", "fillet": "Fillet", "fillets": "Fillets",
    "bandsaw": "Bandsaw", "mincer": "Mincer", "conduit": "Conduit",
    "overlay": "Overlay", "overlays": "Overlays", "chunk": "Chunk",
    "chunks": "Chunks", "seam": "Seam", "seams": "Seams", "cattle": "Cattle",
    "hoist": "Hoist", "production": "Production", "middle": "Middle",
    "section": "Section", "join": "Join", "charm": "Charm", "beef": "Beef",
    "bleeder": "Bleeder", "vest": "Vest", "blood": "Blood", "shell": "Shell",
    "cooler": "Cooler", "roll": "Roll", "shutter": "Shutter", "switch": "Switch",
    "building": "Building", "between": "Between", "skin": "Skin", "pull": "Pull",
    "copy": "Copy", "static": "Static", "tips": "Tips", "bucket": "Bucket",
    "buckets": "Buckets", "exit": "Exit", "entrance": "Entrance", "cloth": "Cloth",
    "gold": "Gold", "server": "Server", "clean": "Clean", "units": "Units",
    "frames": "Frames", "dirt": "Dirt", "shadow": "Shadow", "shadows": "Shadows",
    "doors": "Doors", "windows": "Windows", "flat": "Flat", "main": "Main",
    "meat": "Meat", "pen": "Pen", "pens": "Pens", "gate": "Gate", "fence": "Fence",
    "rack": "Rack", "pipes": "Pipes", "drain": "Drain", "drains": "Drains",
    "signs": "Signs", "hooks": "Hooks", "mats": "Mats", "wheel": "Wheel",
    "produce": "Produce",
    "ornate": "Ornate", "bronz": "Bronze", "bronze": "Bronze",
    "wndw": "Window", "shad": "Shadow", "shads": "Shadows", "frm": "Frame",
    "bdrm": "Bedroom", "sml": "Small", "lrg": "Large", "corr": "Corridor",
    "flr": "Floor", "ovly": "Overlay", "ovlys": "Overlays", "ovrly": "Overlay",
    "plat": "Platform", "bld": "Building", "drs": "Doors", "lgt": "Light",
    "dvr": "Driver",
}
_SEGMENT_LEX = None


def segment_lexicon():
    global _SEGMENT_LEX
    if _SEGMENT_LEX is None:
        lex = {word: word.capitalize() for word in SAFE_SEGMENTS}
        lex.update(SEGMENT_LABELS)
        _SEGMENT_LEX = lex
    return _SEGMENT_LEX


def segment_known(word: str):
    """Split a glued token into known words, or return nothing."""
    lex = segment_lexicon()
    lw = word.lower()
    if lw in lex and len(lw) >= 3:
        return lex[lw]
    n = len(lw)
    if n < 6:
        return None
    best = [None] * (n + 1)
    best[0] = []
    for i in range(n):
        if best[i] is None or len(best[i]) >= 4:
            continue
        for j in range(i + 3, n + 1):
            part = lw[i:j]
            if part in lex:
                cand = best[i] + [part]
                if best[j] is None or len(cand) < len(best[j]):
                    best[j] = cand
    parts = best[n]
    if not parts or not 2 <= len(parts) <= 4:
        return None
    return " ".join(lex[part] for part in parts)


def abattoir_name(token: str):
    """Name a slaughterhouse shell piece when the rest is real words."""
    for prefix in ("abattoir", "abb", "ab"):
        if token.startswith(prefix) and len(token) > len(prefix) + 2:
            tail = segment_known(token[len(prefix):])
            if tail:
                return f"Abattoir {tail}"
    return None


# Tokens that are leftover codes, not words. They are removed from the English.
NOISE_WORDS = {
    "thvy", "tstd", "hvstd", "deta", "rsref", "ilev", "prox", "cnst", "spwn",
    "lirg", "ch", "ex", "abbmain", "abbrack", "stuts", "monkeyt", "tplt", "tpo",
    "abat", "ovrlya",
    "colfix", "mpchristmas", "fragtest", "plog", "embb", "hobar", "debrizz",
    "tunswap", "gcshape", "scriptrt", "rootb", "lp2a", "as", "csx", "cs",
    "mp", "ld", "col", "det", "gen", "lod", "slod", "frag", "frg", "proxy",
    "dummy", "root", "dt", "ela", "wdn", "pq", "mn", "ao", "gua", "id1",
    "des", "nxg", "atr", "exc", "lnb", "knt", "jh", "dyn", "fb", "ca",
    "mesh", "ych", "reh", "mph", "osp", "lgb", "lga", "sta", "mst", "rpt",
    "hlw", "ele", "wdr", "loa", "prh", "amo", "dev", "pre", "ing",
}

LEADING_CODES = re.compile(
    r"^(?:xs|xs3|sum|reh|hei|ba|vw|sf|tr|h4|gr|ex|exc|apa|bkr|imp|sm|xm|xm3|ch|lr|lr2|"
    r"lts|lux|pil|stt|sr|ar|as|bh1|dt1|id1|kt1|sc1|ss1|vb|hw1|po1|cs\d*|ela|ng|des|db|lf|exile1)_"
)

# Glued or abbreviated tokens that the catalog left as one word.
EXTRA_WORDS = {
    "fakeid": "", "boxdl": "Driver's License Box", "fncres": "Residential Fence",
    "sns": "SNS", "emis": "Light", "refl": "Reflection", "scr": "Screen",
    "num": "Number", "bd": "Board", "dia": "Diamond", "hrt": "Heart", "spd": "Spade",
    "forsale": "For Sale", "offchair": "Office Chair", "facgate": "Facility Gate",
    "cloudhat": "Cloud", "weeddead": "Dead Weed", "srifle": "Sniper Rifle",
    "rollerp": "Roller", "mang": "Mangrove", "atm": "ATM", "bbq": "Barbecue",
    "printmachine": "Printer",
    "fncsec": "Security Fence", "fnccorgm": "Corrugated Fence", "fnclog": "Log Fence",
    "fnclink": "Chain-Link Fence", "arenalights": "Arena Lights", "arenastruc": "Arena Structure",
    "lampa": "Lamp", "lampb": "Lamp", "lampc": "Lamp", "trpy": "Trophy",
    "roofvent": "Roof Vent", "barier": "Barrier", "bedrmdoor": "Bedroom Door",
    "tunn": "Tunnel", "cntl": "Control", "lrggate": "Large Gate", "satdish": "Satellite Dish",
    "tshirt": "T-Shirt", "bdrm": "Bedroom", "emerg": "Emergency", "alrm": "Alarm",
    "mguns": "Machine Guns", "assmg": "Assault MG", "fluoro": "Fluorescent Light",
    "collisionfix": "Collision", "stairsdetail": "Stairs", "outter": "Outer",
    "kitch": "Kitchen", "kitche": "Kitchen", "kdollar": "Thousand Dollar",
    "boxmag": "Box Magazine", "flsh": "Flashlight", "inflategates": "Inflatable Gate",
    "doorl": "Left Door", "doorr": "Right Door", "radiomast": "Radio Mast",
    "boogieboard": "Boogie Board", "prtmachine": "Printer", "pris": "Prison",
    "warem": "Warehouse", "tvstand": "TV Stand", "daught": "Daughter",
    "wastel": "Wasteland", "sidelrg": "Large Side", "trans": "Glass",
    "farmhs": "Farmhouse", "stilthouse": "Stilt House", "sdriver": "Screwdriver",
    "conslift": "Construction Lift", "gascyl": "Gas Cylinder", "dstpillar": "Pillar",
    "prlg": "Prologue", "towercrane": "Tower Crane", "coldr": "Cold Room",
    "hazmat": "Hazmat Suit", "cargoship": "Cargo Ship", "hospitaldoors": "Hospital Door",
    "cardpoker": "Card Poker", "brkbottle": "Broken Bottle", "cablespool": "Cable Spool",
    "hrocket": "Homing Rocket", "rboost": "Rocket Boost", "balcfnc": "Balcony Fence",
    "heistdoor": "Heist Door", "frenchdoors": "French Door", "cropduster": "Crop Duster",
    "gunlocker": "Gun Locker", "duffbag": "Duffel Bag", "lightrig": "Light Rig",
    "blckjack": "Blackjack", "truktrailer": "Truck Trailer", "conftable": "Conference Table",
    "dinechair": "Dining Chair", "pornmag": "Magazine", "aitablet": "Tablet",
    "sandcas": "Sandcastle", "sealife": "Sea Life", "sglasses": "Glasses",
    "trailr": "Trailer", "paintbckt": "Paint Bucket", "oilbot": "Oil Bottle",
    "statio": "Station", "lplate": "License Plate", "sidesml": "Small Side",
    "metv": "TV", "sprunk": "Sprunk", "emp": "EMP", "vinewood": "Vinewood",
    "flecca": "Fleeca", "gruppe": "Gruppe Sechs", "camhedz": "Camhedz",
    "hotdogstand": "Hot Dog Stand", "gdoor": "Garage Door", "graf": "Graffiti",
    "pstr": "Poster", "bdgr": "Bridge", "heli": "Helicopter", "batle": "Battle",
    "intwaremed": "Warehouse", "billb": "Billboard", "deton": "Detonator",
    "jugg": "Juggernaut", "mech": "Mechanic", "pharm": "Pharmacy",
    "driser": "Riser", "telegwall": "Telegraph Pole", "hgrdoors": "Hangar Door",
    "mchalkbrd": "Chalkboard", "snsmk": "SNS Mk II", "prplr": "Propeller",
    "blnds": "Blinds", "bckstrs": "Stairs", "strgt": "Straight", "corr": "Corridor",
    "midapt": "Apartment", "debr": "Debris", "stai": "Stairs", "atrgl": "Atrium Glass",
    "atrcol": "Atrium Column", "exball": "Exercise Ball", "vaubar": "Vault Bars",
    "fibl": "FIB", "bedtable": "Bedside Table", "armoir": "Armoire",
    "vasedead": "Dead Flowers", "vasefresh": "Fresh Flowers",
    "abox": "Ammo Box", "tomd": "Tomb", "armk": "Mk II", "micro": "Micro",
    "dest": "Destroyed", "cons": "Console", "scuz": "Dirt", "vfx": "Effect",
    "mnds": "Mound", "plaq": "Plaque", "brdg": "Bridge", "strs": "Stairs",
    "furn": "Furniture", "clsd": "Closed", "sprklr": "Sprinkler", "deadl": "Deadline",
    "trev": "Trevor", "sig": "Sign", "supp": "Suppressor", "cont": "Container",
    "para": "Parachute", "rail": "Rail", "cigs": "Cigarette",
    "contr": "Container", "elec": "Electric",
    "serv": "Service", "mic": "Microphone", "bmu": "Building Maintenance Unit",
    "lobby": "Lobby", "lobay": "Loading Bay", "coastboulder": "Boulder",
    "searocks": "Sea Rock", "saltconcclustr": "Concrete Cluster",
    "tat2stuff": "Tattoo Supply", "selectclothslrig": "Clothes Rail",
    "carwareware": "Warehouse", "carware": "Warehouse", "carwareoffice": "Office",
    "carwareback": "Warehouse Back", "carwarecar": "Car",
    "carwarecareware": "Warehouse", "carwarecarware": "Warehouse",
    "carwareconc": "Concrete", "carwarecorner": "Corner",
    "carwareofficeset": "Office Set",
    "carwarecarewaremodwalss": "Warehouse Walls",
    "carwarecarwarestuffzeb": "Warehouse Stuff",
    "carwarewarecardirtovly": "Car Dirt Overlay",
    "propintxmas": "Christmas", "cntrdoor": "Center Door",
    "mpmidapart": "Apartment", "dwslope": "Downhill Slope", "arcad": "Arcade",
    "sm": "Small", "blueprt": "Blueprint", "waresml": "Small Warehouse",
    "cbcrate": "Crate", "studapart": "Studio Apartment", "mansiontv": "TV",
    "concchips": "Concrete Chip", "crocclips": "Crocodile Clip", "monhut": "Hut",
    "beggers": "Beggar", "sweed": "Seaweed", "bouy": "Buoy", "exting": "Extinguisher",
    "fncply": "Plywood Fence", "forsalejr": "For Sale", "plas": "Plastic",
    "ftowel": "Towel", "haybale": "Hay Bale", "acce": "Acceleration",
    "motobike": "Motorcycle", "medstation": "Medical Station", "postit": "Sticky Note",
    "saplin": "Sapling", "secdoor": "Security Door", "ventsystem": "Vent",
    "warehseshelf": "Warehouse Shelf", "hloop": "Loop", "d2beds": "Bed",
    "mirr": "Mirror", "kitc": "Kitchen", "chand": "Chandelier", "ktcn": "Kitchen",
    "framebd": "Frame", "framehl": "Frame", "doorel": "Door",
    "hospseating": "Hospital Seat", "porndvd": "DVD", "tatstuff": "Tattoo Supply",
    "barbchair": "Barber Chair", "serverhub": "Server", "ledstrip": "LED Strip",
    "abattoirsubshell": "Abattoir", "bmd": "BMD", "tun09junk": "Junk",
    "osphatch": "Hatch", "edgeblends": "Edge Blend", "boodyhand": "Bloody Hand",
    "coastsmalrock": "Small Rock", "coastbigroc": "Big Rock", "coastrok": "Rock",
    "farmshad": "Farm Shadow", "sidebrdlngb": "Sideboard", "cfemlight": "Light",
    "strpprvrmcrt": "Private Room Curtain", "strpdrfrm": "Door Frame",
    "strmncrt": "Main Curtain", "strpfrntpl": "Front Panel", "strpstglt": "Stage Light",
    "strpstgtrm": "Stage Trim", "srvrtwrsfd": "Server", "btrmdr": "Bathroom Door",
    "hndtrk": "Hand Truck", "nxg07b": "Weed", "tun07b": "Tunnel",
    "x17dlc": "Facility", "mpint": "Interior", "smashedtray": "Smashed Tray",
    "fleeca": "Fleeca", "hwbowl": "Bowl", "rugwooll": "Large Wool Rug",
    "rugwoolm": "Medium Wool Rug", "rugwools": "Small Wool Rug",
    "avunitl": "Large AV Unit", "avunitm": "Medium AV Unit", "avunits": "Small AV Unit",
    "sofa2seat": "2-Seat Sofa", "sofa3seat": "3-Seat Sofa", "lightpendant": "Pendant Light",
    "sideboardl": "Large Sideboard", "sideboardm": "Medium Sideboard",
    "artwalll": "Large Wall Art", "artwallm": "Medium Wall Art", "artwalls": "Small Wall Art",
    "bullpupriflem": "El Strickler",
    "bullpuprifle": "Bullpup Rifle", "carbinerifle": "Carbine Rifle",
    "specialcarbine": "Special Carbine", "heavysniper": "Heavy Sniper",
    "combatmg": "Combat MG", "marksmanrifle": "Marksman Rifle",
    "pumpshotgun": "Pump Shotgun", "assaultrifle": "Assault Rifle",
    "microsmg": "Micro SMG", "appistol": "AP Pistol", "combatpistol": "Combat Pistol",
    "snspistol": "SNS Pistol", "heavypistol": "Heavy Pistol", "minismg": "Mini SMG",
    "assaultsmg": "Assault SMG", "sniperrifle": "Sniper Rifle",
    "bullpupshotgun": "Bullpup Shotgun", "heavyshotgun": "Heavy Shotgun",
    "compactrifle": "Compact Rifle", "militaryrifle": "Military Rifle",
    "heavyrifle": "Heavy Rifle", "tacticalrifle": "Tactical Rifle",
    "machinepistol": "Machine Pistol", "ceramicpistol": "Ceramic Pistol",
    "vintagepistol": "Vintage Pistol", "marksmanpistol": "Marksman Pistol",
    "dbshotgun": "Double Barrel Shotgun", "sawnoffshotgun": "Sawed-Off Shotgun",
    "assaultshotgun": "Assault Shotgun", "gusenberg": "Gusenberg Sweeper",
    "grenadelauncher": "Grenade Launcher", "hominglauncher": "Homing Launcher",
    "compactlauncher": "Compact Launcher", "railgun": "Railgun",
    "stungun": "Stun Gun", "flaregun": "Flare Gun", "minigun": "Minigun",
    "revolver": "Revolver", "navyrevolver": "Navy Revolver",
    "doubleaction": "Double-Action Revolver",
}

WEAPON_STEMS = {
    "bullpuprifle", "carbinerifle", "specialcarbine", "heavysniper", "combatmg",
    "marksmanrifle", "pumpshotgun", "assaultrifle", "pistol", "smg", "revolver",
    "snspistol", "heavypistol", "microsmg", "appistol", "combatpistol", "minismg",
    "assaultsmg", "sniperrifle", "bullpupshotgun", "heavyshotgun", "compactrifle",
    "militaryrifle", "heavyrifle", "tacticalrifle", "machinepistol", "mg",
    "sawnoffshotgun", "assaultshotgun", "dbshotgun", "marksmanpistol",
}


def dictionary_words() -> set:
    path = "ObjectLabel.dict.txt"
    words = set()
    if not os.path.exists(path):
        return words
    with open(path, encoding="utf-8") as fin:
        for line in fin:
            if not line or line[0] == "#":
                continue
            word = line.split("\t", 1)[0].strip().lower()
            if word:
                words.add(word)
    return words


DICT_WORDS = None


KEEP_SHORT = {"tv", "mg", "id", "pc", "dj", "av", "mk"}
ROMAN = {"ii": "II", "iii": "III", "iv": "IV"}
ACRONYMS = {
    "tv": "TV", "mg": "MG", "smg": "SMG", "id": "ID", "pc": "PC", "dj": "DJ",
    "vip": "VIP",
    "av": "AV", "atm": "ATM", "cctv": "Security Camera", "fmj": "FMJ", "cia": "CIA",
    "emp": "EMP", "led": "LED", "dvd": "DVD", "usb": "USB", "gps": "GPS",
    "lsd": "LSD",
    "rpg": "RPG", "sns": "SNS", "bmd": "BMD", "fib": "FIB", "mk": "Mk",
}
SHORT_WORDS = {
    "bth": "Bathroom", "bdr": "Bedroom", "btn": "Button", "ofc": "Office",
    "adj": "Adjustable", "amb": "", "anim": "", "miss": "", "mdm": "Medium", "csr": "Showroom",
    "trukwreck": "Truck Wreck", "sunktyre": "Sunken Tyre", "frklft": "Forklift",
    "cam": "Camera", "atta": "Mount",
    "cardpile": "Cardboard Pile", "rubweed": "Tumbleweed", "plasbot": "Plastic Bottle",
    "ciggy": "Cigarette", "cigbuts": "Cigarette Butts", "cigends": "Cigarette Butts",
    "ciglight": "Cigarette Lighter", "cigpak": "Cigarette Pack", "methcigs": "Meth Cigarettes",
    "amp": "Amplifier", "ammunation": "Ammunition", "wareshelf": "Warehouse Shelf",
    "bikechock": "Bike Chock", "wlife": "Wildlife", "boxpp": "Box",
    "pbus": "Prison Bus", "policet": "Police Transporter", "secpanel": "Security Panel",
    "exshort": "Extra Short", "gefangnis": "Prison", "technologie": "Technology",
    "coke": "Cocaine", "bakingsoda": "Baking Soda", "boxeddoll": "Boxed Doll",
    "dollboxfolded": "Folded Doll Box", "fullscoop": "Full Scoop", "fullsieve": "Full Sieve",
    "mould": "Mold", "powderedmilk": "Powdered Milk", "testtubes": "Test Tubes",
    "mortalpestle": "Mortar and Pestle", "cokebag": "Cocaine Bag", "cokecabinet": "Cocaine Cabinet",
    "gcase": "Gun Case", "boxdriverl": "Driver's License Box",
    "bundledriverl": "Driver's License Bundle", "singledriverl": "Driver's License",
    "bundlepassports": "Passport Bundle", "foiltipper": "Foil Tipper",
    "magnifyingglass": "Magnifying Glass", "fertiliser": "Fertilizer",
    "hcacid": "Hydrochloric Acid", "sacid": "Sulfuric Acid", "papercutter": "Paper Cutter",
    "moneyream": "Ream of Money", "paperream": "Ream of Paper",
    "wpnwall": "Weapon Wall", "bloodymachete": "Bloody Machete", "chemset": "Chemistry Set",
    "usaf": "Air Force Jet",
    "floorscratches": "Floor Scratches", "pillarround": "Round Pillar", "lght": "Light",
    "iaa": "Intelligence Agency", "floordetails": "Floor Details",
    "corlowfilecab": "Low Filing Cabinet",
    "avisamagnet": "Avisa Magnet", "ghostjohnny": "Ghost Johnny",
    "ghostrurmeth": "Ghost Rural Meth", "ghostsalton": "Ghost Salton",
    "ghostskidrow": "Ghost Skid Row", "ghostzombie": "Ghost Zombie",
    "hangerdoorleft": "Left Hangar Door", "hangerdoorright": "Right Hangar Door",
    "hangerdoorl": "Left Hangar Door", "hangerdoorr": "Right Hangar Door",
    "magnethoist": "Magnet Hoist", "magneticlocks": "Magnetic Locks",
    "roostercrate": "Rooster Crate",
    "sminigun": "Minigun", "loadingdoors": "Loading Doors", "lightp": "Light",
    "secwin": "Security Window", "walldet": "Wall Details", "walldetails": "Wall Details",
    "squarehatches": "Square Hatches", "siderooms": "Side Rooms", "sroom": "Side Room",
    "ventsold": "Old Vents", "cargocontainers": "Cargo Containers", "waterproxy": "Water",
    "armorcrate": "Armor Crate", "armycrate": "Army Crate",
    "cashwrapped": "Wrapped Cash", "cbkeycard": "Keycard", "cfdoor": "Farm Door",
    "chickengoop": "Chicken Goop", "clawmark": "Claw Mark", "cratelspd": "Police Crate",
    "deercarcass": "Deer Carcass", "elevdoor": "Elevator Door", "xlar": "Extra Large",
    "goopcrate": "Goop Crate", "hddcase": "Hard Drive Case",
    "laptoplscm": "Car Meet Laptop", "lgstretcher": "Large Stretcher",
    "xsmall": "Extra Small", "lspd": "Police", "lspdsign": "Police Sign",
    "lscm": "Car Meet", "mazebankcard": "Maze Bank Card",
    "milkncookies": "Milk and Cookies", "peterscap": "Peter's Cap",
    "seasharktarp": "Jet Ski Tarp", "shaftdoor": "Shaft Door",
    "shipdoorfrm": "Ship Door Frame", "snowfort": "Snow Fort", "torncloth": "Torn Cloth",
    "vestcrate": "Vest Crate", "wastedis": "Waste Disposal", "woodshavings": "Wood Shavings",
    "xmaxtree": "Christmas Tree", "yarduv": "Yard", "yetifootprint": "Yeti Footprint",
    "yetifootprintr": "Right Yeti Footprint", "yetifur": "Yeti Fur",
    "yrdwallsafe": "Yard Wall Safe", "ceilingllight": "Ceiling Light",
    "soundsheild": "Sound Shield",
    "notbrd": "Notice Board", "brd": "Board", "deskdressing": "Desk Decorations",
    "apdlc": "",
    "lampmod": "Lamp", "staffup": "Upstairs Staff", "wlpp": "Wall", "decdirt": "Dirt",
    "petersuit": "Peter's Suit",
    "casinochips": "Casino Chips", "coff": "Coffee", "coffe": "Coffee",
    "striplight": "Strip Light",
    "champset": "Champagne Set", "toulene": "Toluene",
    "maint": "Maintenance", "grapessed": "Grapeseed", "grapeseed": "Grapeseed",
    "robo": "Robot", "dimaondbox": "Diamond Box",
    "bldr": "Boulder", "fibstair": "FIB Stairs", "methtrailer": "Meth Trailer",
    "tankercrash": "Tanker Crash", "tankerexplosion": "Tanker Explosion",
    "tvsmash": "TV Smash",
    "trailerparka": "Trailer Park", "trailerparkb": "Trailer Park",
    "trailerparkc": "Trailer Park", "trailerparkd": "Trailer Park",
    "trailerparke": "Trailer Park",
    "crnr": "Corner", "gatepost": "Gate Post", "gatel": "Left Gate", "gater": "Right Gate",
    "fncpeir": "Pier Fence", "bshelf": "Shelf", "nugets": "Nuggets",
    "gardnght": "Garden Light", "gatecom": "Compound Gate", "glasscutter": "Glass Cutter",
    "grumandoor": "Gruman Door", "gshotsensor": "Gunshot Sensor",
    "hayb": "Hay Bale", "haybailer": "Hay Baler", "haybail": "Hay Bale",
    "hifi": "Hi-Fi", "homeles": "Homeless", "coverd": "Covered",
    "gardoor": "Garage Door", "pseat": "Seat", "accel": "Acceleration",
    "runier": "Ruiner", "icrocket": "Rocket", "deiseltank": "Diesel Tank",
    "oldcrane": "Old Crane", "inout": "In-Out", "bloodsplat": "Blood Splatter",
    "jyard": "Junkyard", "mpdoor": "Door", "balastrude": "Balustrade",
    "bankdoors": "Bank Doors", "breakmast": "Broken Mast",
    "dstcover": "Cover", "dstplanter": "Planter", "dstsign": "Sign",
    "filmset": "Film Set", "dorway": "Doorway", "loggneon": "Logger Neon",
    "motox": "Motocross", "specops": "Spec Ops",
    "rollerpress": "Roller Press", "commaclub": "Comma Club",
    "aextra": "", "dtest": "",
    "reflecttrig": "Reflection Trigger", "dfloor": "Dance Floor",
    "lightproxy": "", "wbeach": "West Beach", "djlp": "Record Crate",
    "hdoor": "Interior Door", "bobbleheadlightrig": "Bobblehead Light Rig",
    "supermod": "Lowrider Workshop", "lframe": "Frame",
    "gtaplus": "GTA Plus", "gplanks": "Gangplank",
    "deckobservationpod": "Observation Deck", "lrunwaylights": "Runway Lights",
    "opaquewins": "Opaque Windows", "reardecal": "Rear Decal",
    "dmmy": "", "shadowpxy": "Shadow", "idoors": "Interior Doors",
    "rearovrly": "Rear Overlay", "rearpipes": "Rear Pipes",
    "lampsref": "Lamp Reflection", "ovrlya": "Overlay", "ovrlyb": "Overlay",
    "carrierhang": "Carrier Hangar", "carrierhangref": "Carrier Hangar Reflection",
    "carrierhang2ref": "Carrier Hangar Reflection", "carrierhang3ref": "Carrier Hangar Reflection",
    "carstair": "Carrier Stair", "hangrear": "Hangar Rear",
    "grnd": "Ground", "aniem": "Animated", "intube": "Tube",
    "lollywall": "Lollipop Wall", "mascottes": "Mascots",
    "licencep": "Licence Plate", "scifi": "Sci-Fi", "ems": "Lights",
    "greeenlight": "Green Light", "vipl": "VIP", "buildingx": "Flying Saucer",
    "dystdecal": "Dystopian Decal", "dystplane": "Dystopian Plane",
    "dystplaneb": "Dystopian Plane", "wallglue": "Wall Glue",
    "shipdecals": "Ship Decals", "shipdetails": "Ship Details",
    "sfnight": "Sci-Fi Night", "spkr": "Speaker", "copp": "Copper",
    "appar": "Apparatus", "hplate": "Hot Plate", "glvbox": "Glove Box",
    "eqpt": "Equipment", "cem": "Cement", "cemtrolly": "Trolley",
    "pspt": "Passport", "methlab": "Meth Lab",
    "traingrnd": "Train Ground", "mudpud": "Mud Puddle",
    "tpoff": "Top Office", "bsnt": "Basement", "cdbt": "",
    "mpsecurityfix": "Security Fix", "bitsnbobs": "Bits and Bobs",
    "carwarebitsnbobs": "Bits and Bobs",
    "carwareoff": "Office", "overs": "Overlays",
    "pctower": "PC Tower", "avengerchair": "Avenger Chair",
    "vancrate": "Van Crate", "moderncrate": "Crate", "xplv": "Explosive",
    "lightbl": "Long Light", "lbth": "Booth", "cyllight": "Cylinder Light",
    "studiolo": "Study", "cmptower": "Computer Tower", "aven": "Avenger",
    "serversml": "Small Server", "servermed": "Medium Server",
    "serverhubsml": "Small Server Hub", "serverh": "Server Racks",
    "serverhsml": "Small Server Room", "serverp": "Server Row",
    "pdluxe": "Deluxe", "brfcase": "Briefcase", "weaponcasem": "Weapon Case",
    "colle": "Figure", "prbubble": "Princess Robot Bubblegum",
    "rsrcomm": "Republican Space Ranger Commander",
    "rsrgeneric": "Republican Space Ranger", "chipsmachine": "Chip Machine",
    "absman": "Abstract Man", "securitycam": "Security Camera",
    "wetfloorsn": "Wet Floor Sign", "boxg": "Storage Bins", "boxgt": "Stacked Bins",
    "metroelecpolecurve": "Curved Metro Pole",
    "metroelecpolenarrow": "Narrow Metro Pole",
    "metroelecpolestation": "Station Metro Pole",
    "elecpole": "Metro Pole", "singlel": "Left", "singler": "Right",
    "statseat": "Station Seat", "infoscreen": "Information Screen",
    "signroutes": "Route Sign", "signlossantos": "Los Santos Sign",
    "advertmid": "Advertisement", "flurlgt": "Fluorescent Light",
    "emrglgt": "Emergency Light", "lgtemg": "Emergency Light",
    "firbel": "Fire Bell", "crdbox": "Cardboard Box",
    "shvbrush": "Shaving Brush", "looroll": "Toilet Roll",
    "cliipbit": "Hair Clip", "aboxes": "Ammo Boxes", "bktmop": "Mop Bucket",
    "washpow": "Washing Powder", "windowair": "Window Air Conditioner",
    "windowsmall": "Small Window", "windowutil": "Utility Window",
    "tablesml": "Small Table", "paproll": "Paper Towel",
    "baracho": "Barracho", "shelfrk": "Shelf Rack", "methsweets": "Sweets Shelf",
    "liqshelfa": "Liquor Shelf", "liqshelfb": "Liquor Shelf",
    "liqshelfc": "Liquor Shelf", "liqshelfd": "Liquor Shelf", "liqshelfe": "Liquor Shelf",
    "beerpat": "Patriot Beer", "beerpis": "Pisswasser Beer",
    "beerben": "Benedict Beer", "beerbla": "Blarneys Beer",
    "beerdus": "Dusche Beer", "beerjak": "Jakey's Beer",
    "beerlog": "Logger Beer", "beerbar": "Barracho Beer",
    "beeram": "A.M. Beer", "beerpride": "Pride Beer",
    "flowerdisp": "Flower Display",
    "baglrg": "Large Bag", "bagsml": "Small Bag",
    "bsbag": "Burger Shot Bag", "bscup": "Burger Shot Cup",
    "dinetable": "Dining Table", "kitchtable": "Kitchen Table",
    "displayc": "Display Cabinet", "doorframe": "Door Frame",
    "doorfrmwide": "Wide Door Frame", "emptybot": "Empty Bottle",
    "fanltoff": "Ceiling Fan Off", "fanltonbas": "Ceiling Fan Base",
    "ironbrd": "Ironing Board", "washmach": "Washing Machine",
    "wickbskt": "Wicker Basket", "walllighton": "Wall Light On",
    "fhglassfrm": "Glass Frame", "fhglassfrmsml": "Small Glass Frame",
    "fhglassairfrm": "Glass Pane",
    "gassweets": "Gas Station Sweets", "gassweetcount": "Gas Station Sweet Counter",
    "airp": "Airport", "mntn": "Mountain", "smll": "Small",
    "screwdvr": "Screwdriver", "screwdrivr": "Screwdriver",
    "scortchmark": "Scorch Mark", "ropetyre": "Rope Tyre",
    "proto": "Prototype", "sprink": "Sprinkler",
    "glsshards": "Glass Shards", "choc": "Chocolate",
    "balep": "Bale", "cfcarcass": "Carcass", "gravyard": "Graveyard",
    "paynspray": "Pay 'n' Spray", "dinetble": "Dining Table",
    "hdphones": "Headphones", "portaglass": "Portable Glass",
    "trafficdiv": "Traffic Divider", "chickcrates": "Chicken Crates",
    "whickchair": "Wicker Chair", "whickerchair": "Wicker Chair",
    "flatscreentv": "Flat Screen TV", "soapdispencer": "Soap Dispenser",
    "cbankvaulgate": "Bank Vault Gate", "cbankvauldoor": "Bank Vault Door",
    "cbankcountdoor": "Bank Counter Door", "genbankdoor": "Bank Door",
    "carrierdoorl": "Left Carrier Door", "carrierdoorr": "Right Carrier Door",
    "trlrdoor": "Trailer Door", "shamp": "Shampoo", "snak": "Snacks",
    "quartpipe": "Quarter Pipe", "rasberryclean": "Raspberry Cleaner",
    "stoneshroom": "Stone Mushroom", "notop": "No Top", "exer": "Exercise",
    "diggerbkt": "Digger Bucket", "armscrate": "Arms Crate",
    "servercln": "Server", "lsfd": "Fire Department",
    "lsservices": "Los Santos Services", "sapd": "Police Department",
    "asssmg": "Assault SMG", "hvyrif": "Heavy Rifle",
    "mainbitrolldoor": "Main Roller Door", "dressdummy": "Dress Form",
    "pharmbetta": "Betta Boxes", "pharmbox": "Medicine Boxes",
    "pharmdeo": "Deodorant", "pharmstuff": "Battery Packs",
    "popbot": "Cola Bottle", "popcan": "Soda Can",
    "sweetcount": "Sweet Counter", "swtcorn": "Sweetcorn",
    "tomsoup": "Tomato Soup", "tintomsoup": "Tomato Soup",
    "vegsoup": "Vegetable Soup", "choptom": "Chopped Tomatoes",
    "tuna": "Tuna Cans",
    "vhsplayer": "VHS Player", "videotape": "Video Tape",
    "vacuum": "Vacuum Cleaner",
    "signceiling": "Ceiling Sign", "signtri": "Triangular Sign",
    "signtrismall": "Small Triangular Sign", "tyresale": "Tyre Sale",
    "bootdisp": "Boot Display", "cashreg": "Cash Register",
    "knifehold": "Knife Case", "calc": "Calculator",
    "shred": "Paper Shredder", "staple": "Stapler", "print": "Printer",
    "skidders": "Skid Marks", "shitter": "Toilet", "officeext": "Office Exterior",
    "elburroheight": "El Burro Heights", "elburroheights": "El Burro Heights",
    "downtn": "Downtown", "lsia": "LSIA", "delperro": "Del Perro",
    "paletobay": "Paleto Bay", "cypressflats": "Cypress Flats",
    "elysianisland": "Elysian Island", "lapuerta": "La Puerta",
    "murrietaheights": "Murrieta Heights",
    "drugbags": "Drug Bags", "furcoats": "Fur Coats", "furjacket": "Fur Jacket", "furcoats2": "Fur Coats",
    "furcoats3": "Fur Coats", "officedeskcollision": "Office Desk",
    "franklinfix": "Franklin", "emissivefix": "",
    "expl": "Explosive", "minig": "Minigun", "oegg": "Ornate Egg",
    "shide": "Hide", "xldiam": "Extra Large Diamond", "crashedp": "Crashed",
    "louvres": "Louvers", "bunkeddoor": "Bunker Door", "carcreeper": "Car Creeper",
    "gunsmithsupl": "Gunsmith Supplies", "hdsec": "Security Panel",
    "deactive": "Deactivated", "magspile": "Magazine Pile", "missle": "Missile",
    "pmine": "Proximity Mine", "vertmill": "Vertical Mill", "carmod": "Car Mod",
    "doorblocker": "Door Blocker", "gunmod": "Gun Mod",
    "analoguemixer": "Analogue Mixer", "chakrastones": "Chakra Stones",
    "rotarymixer": "Rotary Mixer", "cocaplant": "Coca Plant",
    "casinoclub": "Casino Club", "wiregrass": "Wire Grass",
    "gascutter": "Gas Cutter", "sluce": "Sluice", "palmeto": "Palmetto",
    "platfom": "Platform", "groundcover": "Ground Cover",
    "specialops": "Special Ops", "hillhousedecals": "Hill House Decals",
    "attache": "Attaché", "gasbogey": "Gas Cart", "liferafts": "Life Rafts",
    "stape": "Tape", "witsec": "Witness Protection", "keycodes": "Key Codes",
    "warehousetrolly": "Warehouse Trolley", "apecrate": "Ape Crate",
    "rolladex": "Rolodex", "safedepdoor": "Safe Deposit Door",
    "safedeposit": "Safe Deposit Box", "axel": "Axle", "carelev": "Car Elevator",
    "lappy": "Laptop", "mechbench": "Mechanic Bench", "haybales": "Hay Bales",
    "cratexpld": "Exploding Crate", "flourbags": "Flour Bags",
    "greenlight": "Green Light", "redlight": "Red Light",
    "cadavertray": "Cadaver Tray", "candlelrg": "Large Candle",
    "morguesign": "Morgue Sign", "outofordersign": "Out of Order Sign",
    "zombiestaff": "Zombie Staff", "metromap": "Metro Map",
    "armordrop": "Armor Drop", "constfence": "Construction Fence",
    "gascylinders": "Gas Cylinders", "loadingcrate": "Loading Crate",
    "officeblindsclosed": "Closed Office Blinds", "officeblindsopen": "Open Office Blinds",
    "scubacrate": "Scuba Crate", "shellcrate": "Shell Crate",
    "slidingdoor": "Sliding Door", "slidingdoorframe": "Sliding Door Frame",
    "slidingdoorl": "Left Sliding Door", "slidingdoorr": "Right Sliding Door",
    "sonardevice": "Sonar", "submissile": "Submarine Missile",
    "upgradecrate": "Upgrade Crate", "waterprfcase": "Waterproof Case",
    "empcase": "EMP Case", "aple1a": "Apple", "aple2a": "Apple",
    "nana1a": "Banana", "nana2a": "Banana", "ornge1a": "Orange",
    "ojbot": "Orange Juice", "sodabot": "Soda Bottle", "syrnige": "Syringe",
    "balaclavamichael": "Michael's Balaclava", "beefsplitter": "Beef Splitter",
    "crahsed": "Crashed", "bbbat": "Baseball Bat", "defilied": "Defiled",
    "whalebones": "Whale Bones", "lifeinv": "Lifeinvader", "lestersbed": "Lester's Bed",
    "prologe": "Prologue", "contpod": "Container", "cranelg": "Large Crane",
    "firehose": "Fire Hose", "tiedown": "Tie-Down", "brittlebush": "Brittle Bush",
    "drygrasses": "Dry Grass", "drygrassfronds": "Dry Grass",
    "leafybush": "Leafy Bush", "leafyplant": "Leafy Plant",
    "lizardtail": "Lizard Tail", "meadowpoppy": "Meadow Poppy",
    "wildquinine": "Wild Quinine", "aiprort": "Airport",
    "bagloader": "Bag Loader", "cargoloader": "Cargo Loader",
    "fireexting": "Fire Extinguisher", "luggtrolley": "Luggage Trolley",
    "terlight": "Terminal Light", "towbar": "Tow Bar", "woodsteps": "Wooden Steps",
    "aloevera": "Aloe Vera", "beachball": "Beach Ball", "cardbordbox": "Cardboard Box",
    "cementmixer": "Cement Mixer", "cementbags": "Cement Bags",
    "construcionlamp": "Construction Lamp", "volball": "Volleyball",
    "bskball": "Basketball", "binoc": "Binoculars", "hesco": "Hesco Barrier",
    "fncglass": "Glass Fence", "fncbeach": "Beach Fence",
    "fncconstruc": "Construction Fence", "entityxf": "Entity XF",
    "guage": "Gauge", "parknmeter": "Parking Meter", "portaloo": "Portable Toilet",
    "portacabin": "Portable Cabin", "portasteps": "Portable Steps",
    "potatodigger": "Potato Digger", "roundbailer": "Round Baler",
    "scythemower": "Scythe Mower", "sluicegate": "Sluice Gate",
    "sluicegatel": "Left Sluice Gate", "sluicegater": "Right Sluice Gate",
    "oldplough": "Old Plow", "wreckedcart": "Wrecked Cart", "yaught": "Yacht",
    "breezeblocks": "Breeze Blocks", "digiscanner": "Digital Scanner",
    "harddisk": "Hard Drive", "chophse": "Chop Shop", "imporage": "Impotent Rage",
    "chefield": "Chesterfield", "surve": "Surveillance", "cranecrab": "Crane",
    "constraction": "Construction", "windsur": "Windsurfer",
    "alienhead": "Alien Head", "filmreel": "Film Reel", "mummyhead": "Mummy Head",
    "hamburgher": "Hamburger", "firedoor": "Fire Door", "firedoow": "Fire Door",
    "whshelf": "Warehouse Shelf", "pumpshotgunh": "Pump Shotgun",
    "bullpuprifleh": "Bullpup Rifle", "heavyrifleh": "Heavy Rifle",
    "singleshoth": "Single Shot", "dble": "Double",
    "rigb": "Rig", "rigc": "Rig", "rigd": "Rig", "rige": "Rig",
    "rigf": "Rig", "rigg": "Rig", "righ": "Rig",
    "streamerengine": "Streamer Engine", "streamerfuselage": "Streamer Fuselage",
    "streamerleftwing": "Left Streamer Wing", "streamerrightwing": "Right Streamer Wing",
    "streamertail": "Streamer Tail", "streamertailwing": "Streamer Tail Wing",
    "liftshaft": "Elevator Shaft", "malldoors": "Mall Doors", "penthousedoor": "Penthouse Door",
    "pene": "Penetrator", "dege": "Arcade Cabinet", "degenatron": "Arcade Cabinet",
    "gett": "Getting", "sizz": "Sizzle",
    "brolly": "Umbrella",
    "matress": "Mattress", "gendoor": "Door", "disptray": "Display Tray",
    "newtun": "Tunnel", "lngprop": "Lounge", "off": "Off", "deadlift": "Deadlift",
    "hdd": "Hard Drive", "ecg": "ECG Monitor", "cnc": "CNC Machine", "vcr": "VCR",
    "advancedrifle": "Advanced Rifle", "cutscene": "",
}
LEVEL_WORDS = None


def level_words() -> set:
    path = "ObjectLabel.levels.txt"
    words = set()
    if not os.path.exists(path):
        return words
    with open(path, encoding="utf-8") as fin:
        for line in fin:
            if not line or line[0] == "#":
                continue
            word = line.split("\t", 1)[0].strip().lower()
            if word:
                words.add(word)
    return words


def split_glued(word: str):
    """Split a glued token such as logpile into common words, fewest pieces first."""
    global LEVEL_WORDS
    if LEVEL_WORDS is None:
        LEVEL_WORDS = level_words()
    n = len(word)
    if n < 6:
        return None
    best = [None] * (n + 1)
    best[0] = []
    for i in range(n):
        if best[i] is None:
            continue
        for j in range(i + 3, n + 1):
            part = word[i:j]
            if part in LEVEL_WORDS:
                cand = best[i] + [part]
                if best[j] is None or len(cand) < len(best[j]):
                    best[j] = cand
    parts = best[n]
    if not parts or len(parts) < 2 or len(parts) > 3:
        return None
    return " ".join(p.capitalize() for p in parts)


def show_token(token: str) -> str:
    if any(c.isupper() for c in token):
        return token
    return token.capitalize()


# Stems glued onto "door" / "dr". The value is the word in front of Door.
DOOR_STEMS = {
    "back": "Back", "front": "Front", "frnt": "Front", "dine": "Dining",
    "room": "Room", "slide": "Sliding", "ward": "Wardrobe", "store": "Store",
    "main": "Main", "screen": "Screen", "glass": "Glass", "metal": "Metal",
    "wood": "Wooden", "garage": "Garage", "shop": "Shop", "side": "Side",
    "cell": "Cell", "vault": "Vault", "vaul": "Vault", "bank": "Bank",
    "office": "Office", "bath": "Bathroom", "bed": "Bedroom", "bedrm": "Bedroom",
    "closet": "Closet", "patio": "Patio",
    "btrm": "Bathroom", "sec": "Security", "cntr": "Center", "french": "French",
    "heist": "Heist", "hospital": "Hospital", "elev": "Elevator",
    "elevator": "Elevator", "teller": "Teller", "tel": "Teller", "fib": "FIB",
    "fibl": "FIB",
}


def _in_dict(low: str) -> bool:
    global DICT_WORDS
    if DICT_WORDS is None:
        DICT_WORDS = dictionary_words()
    return low in DICT_WORDS


def tidy_order(phrase: str) -> str:
    """Bowl Ornate reads as Ornate Bowl. The model puts the adjective last."""
    words = phrase.split()
    if len(words) >= 2 and words[-1] in {"Ornate", "Bronze", "Folded"}:
        words = [words[-1], *words[:-1]]
    return " ".join(words)


def door_phrase(low: str):
    """backdoor, warddoorl, warddr, teldr → a door name, or nothing."""
    if not low or ("door" not in low and not low.endswith("dr")):
        return None
    side = ""
    body = low
    if len(body) > 5 and body[-1] in "lr" and "door" in body[:-1]:
        side = "Left " if body[-1] == "l" else "Right "
        body = body[:-1]
    if body.startswith("door") and body.endswith("short"):
        return f"{side}Short Door"
    label = None
    if body.endswith("door") and len(body) > 4:
        stem = body[:-4]
        stem_key = re.sub(r"\d+", "", stem)
        label = DOOR_STEMS.get(stem) or DOOR_STEMS.get(stem_key)
    elif body.endswith("dr") and len(body) > 2:
        label = DOOR_STEMS.get(body[:-2])
    if not label:
        return None
    return f"{side}{label} Door"


def _lex_hit(low: str):
    """English for a piece that is already a word, abbreviation, or glued words."""
    if not low or len(low) < 3:
        return None
    if low in EXTRA_WORDS and EXTRA_WORDS[low]:
        return EXTRA_WORDS[low]
    if low in COMPOUND_WORDS:
        return COMPOUND_WORDS[low]
    if _in_dict(low):
        return low.capitalize()
    door = door_phrase(low)
    if door:
        return door
    seg = segment_known(low)
    if seg and " " in seg:
        return tidy_order(seg)
    return None


def _household(low: str):
    """towelfld is a folded towel. The fld tail is the state, not part of the noun."""
    if low.endswith("fld") and len(low) > 6:
        hit = _lex_hit(low[:-3])
        if hit:
            return f"Folded {hit}"
    return _lex_hit(low)


def expand_prop_token(low: str):
    """Split a residential or door token that glues a set code onto a real word.

    v_res_mbowl glues the bathroom set code onto bowl. v_ilev_frnkwarddr glues
    Franklin, wardrobe, and door. The dictionary never contains those strings,
    and the short ones are below the length the generic splitter will cut.
    """
    if not low or len(low) < 4:
        return None
    if low.startswith("frnk"):
        rest = door_phrase(low[4:])
        if rest:
            return f"Franklin {rest}"
    if low.startswith("eps"):
        rest = door_phrase(low[3:])
        if rest:
            return f"Epsilon {rest}"
    door = door_phrase(low)
    if door:
        return door
    if _in_dict(low):
        return None
    variant = re.fullmatch(r"([a-z]{3,}?)(\d+)([a-z]?)", low)
    if variant:
        stem = variant.group(1)
        if stem in EXTRA_WORDS and EXTRA_WORDS[stem]:
            return EXTRA_WORDS[stem]
    # atrglswap and armoirmove. Only a known abbreviation, so cashmove stays.
    for noise in ("swap", "move"):
        if low.endswith(noise) and len(low) > len(noise) + 3:
            stem = low[: -len(noise)]
            if stem in EXTRA_WORDS and EXTRA_WORDS[stem]:
                return EXTRA_WORDS[stem]
    # mbath is m + bath, mbowl is m + bowl, but mbbed is mb + bed. The set
    # code shares a letter with a noun that starts with b, so keep the peel
    # whose remainder is the longer real word.
    if low.startswith("mb") and len(low) > 4:
        found = []
        for n in (2, 1):
            hit = _household(low[n:])
            if hit:
                found.append((len(low) - n, hit))
        if found:
            found.sort(key=lambda item: item[0], reverse=True)
            return found[0][1]
    if low.startswith("wc") and len(low) > 4:
        hit = _household(low[2:])
        if hit:
            return hit
    if low.startswith("w") and len(low) > 4 and low[1:] in {"bowl", "crate", "chair", "box"}:
        hit = _lex_hit(low[1:])
        if hit:
            return f"Wood {hit}"
    return None


def translate_token(token: str, raw: bool = True) -> str:
    """Turn one model-name piece into English, or return nothing for a code fragment.

    raw is False when the token is already English from an earlier pass, so it is
    not split or dropped again.
    """
    global DICT_WORDS
    if DICT_WORDS is None:
        DICT_WORDS = dictionary_words()
    low = token.lower()
    if not low:
        return ""
    if low in ROMAN:
        return ROMAN[low]
    if low in ACRONYMS:
        return ACRONYMS[low]
    if low in SHORT_WORDS:
        return SHORT_WORDS[low]
    if raw and low.endswith("decdirt") and len(low) > len("decdirt"):
        room = re.sub(r"\d+", "", low[: -len("decdirt")])
        rooms = {
            "kitch": "Kitchen", "laun": "Laundry", "stud": "Study", "front": "Front",
            "dining": "Dining", "living": "Living", "hall": "Hall", "sp": "Room",
        }
        return f"{rooms.get(room, room.capitalize())} Dirt"
    if re.fullmatch(r"\d+x", low):
        return low
    if low in EXTRA_WORDS:
        return EXTRA_WORDS[low]
    if raw and low in NOISE_WORDS:
        return ""
    if low in ABBR_MAP:
        expanded = ABBR_MAP[low]
        return "" if expanded.lower() in NOISE_WORDS else expanded
    if low in COMPOUND_WORDS:
        return COMPOUND_WORDS[low]
    if raw:
        peeled = expand_prop_token(low)
        if peeled:
            return peeled
    # cola, colb, coll are collision pieces, not the words they resemble.
    # Only the raw model token is dropped, so an English word like Cold stays.
    if raw and (low == "test" or re.fullmatch(r"col[a-z]", low)):
        return ""
    if low in NOISE_WORDS or re.fullmatch(r"(?:big|med|sml)[a-e]", low):
        return ""
    # A finished name may contain a short word such as CD. Only a raw model token is dropped.
    if raw and len(low) <= 2 and low not in KEEP_SHORT:
        return ""
    # A finished amount such as 100 may stay. Only a raw variant code is dropped.
    if raw and re.fullmatch(r"(?:\d+[a-z]{0,2}|[a-z]\d+[a-z]?)", low):
        return ""
    if low.endswith("mk") and low[:-2] in WEAPON_STEMS:
        stem = EXTRA_WORDS.get(low[:-2]) or split_compound_word(low[:-2])
        return f"{stem} Mk II"
    if low in DICT_WORDS:
        return show_token(token)
    # lampa becomes Lamp. A finished word such as Avisa is left alone.
    if raw and len(low) > 4 and low[-1] in "abclm" and low[:-1] in DICT_WORDS:
        return low[:-1].capitalize()
    if not raw:
        return show_token(token)
    glued = split_glued(low)
    if glued:
        return glued
    if len(low) == 3:
        return ""
    return split_compound_word(low)


def polish_token(token: str) -> str:
    return translate_token(token, raw=False)


def polish_english(text: str) -> str:
    kept = []
    for token in text.split():
        piece = polish_token(token)
        if not piece:
            continue
        for word in piece.split():
            if word.lower() in NOISE_WORDS:
                continue
            # Planter1a is the same planter. 4x is a real size, so it stays.
            pieces = [word]
            variant = re.fullmatch(r"([A-Za-z]{3,})(\d+)([a-z]{1,2})", word)
            if variant and not variant.group(2).endswith("x"):
                global DICT_WORDS
                if DICT_WORDS is None:
                    DICT_WORDS = dictionary_words()
                stem, tail = variant.group(1), variant.group(3).lower()
                if stem.lower() in DICT_WORDS:
                    if tail == "l":
                        pieces = [stem, "Left"]
                    elif tail == "r":
                        pieces = [stem, "Right"]
                    elif tail == "on":
                        pieces = [stem, "On"]
                    elif tail == "off":
                        pieces = [stem, "Off"]
                    elif len(tail) == 1 and tail in "abcf":
                        pieces = [stem]
            for word in pieces:
                if kept and kept[-1].lower() == word.lower():
                    continue
                kept.append(word)
    return " ".join(kept).strip()


PHRASE_FIXES = (
    ("Lap Top", "Laptop"),
    ("Screw Driver", "Screwdriver"),
    ("Crate Closed", "Closed Crate"),
    ("Crate Open", "Open Crate"),
    ("Meat Box Small", "Small Meat Box"),
    ("Glove Box Blue", "Blue Glove Box"),
    ("Glove Box Green", "Green Glove Box"),
    ("Glove Box Red", "Red Glove Box"),
    ("Exercise Ball Blue", "Blue Exercise Ball"),
    ("Exercise Ball Grey", "Grey Exercise Ball"),
    ("Platform Static", "Static Platform"),
    ("Seams Main", "Main Seams"),
    ("Flag Fire Department", "Fire Department Flag"),
    ("Flag Los Santos Services", "Los Santos Services Flag"),
    ("Flag Police Department", "Police Department Flag"),
    ("Sign Airport", "Airport Sign"),
    ("Cash Note", "Banknote"),
    ("Tyre Damaged", "Damaged Tyre"),
    ("Security Camera Camera", "Security Camera"),
    ("Security Camera Small", "Small Security Camera"),
    ("Security Camera Monitor", "Security Monitor"),
    ("Pot Pouri", "Potpourri"),
    ("Crate Ammunition", "Ammunition Crate"),
    ("Crate Jewellery", "Jewellery Crate"),
    ("Crate Wildlife", "Wildlife Crate"),
    ("Track Extra Short", "Extra Short Track"),
    ("Sign Prison", "Prison Sign"),
    ("Sign Technology", "Technology Sign"),
    ("Mortar And Pestle", "Mortar and Pestle"),
    ("Box Cocaine", "Cocaine Box"),
    ("Bag Cocaine", "Cocaine Bag"),
    ("Box Passport", "Passport Box"),
    ("Pen Clip Board", "Pen Clipboard"),
    ("Ream Of Money", "Ream of Money"),
    ("Ream Of Paper", "Ream of Paper"),
    ("Invade And Persuade", "Invade and Persuade"),
    ("Race And Chase", "Race and Chase"),
    ("Board Weapon Wall", "Weapon Wall"),
    ("Hatch Elevator Shaft", "Elevator Shaft Hatch"),
    ("Mall Doors Left", "Left Mall Doors"),
    ("Mall Doors Right", "Right Mall Doors"),
    ("Duffel Bag Gruppe Sechs", "Gruppe Sechs Duffel Bag"),
    ("MG Minigun", "Minigun"),
    ("Reflection Emissives", "Glowing Lights"),
    ("Farm Door Back", "Back Farm Door"),
    ("Farm Door Front", "Front Farm Door"),
    ("Elevator Door Left", "Left Elevator Door"),
    ("Elevator Door Right", "Right Elevator Door"),
    ("Lights Extra Large", "Extra Large Lights"),
    ("Lights Extra Small", "Extra Small Lights"),
    ("Gift Box Extra Large", "Extra Large Gift Box"),
    ("Trophy Car Meet", "Car Meet Trophy"),
    ("Milk And Cookies", "Milk and Cookies"),
    ("Yeti Furniture", "Yeti Fur"),
    ("Light Main Upstairs Staff", "Main Upstairs Staff Light"),
    ("DJ Kitchen Mixer", "DJ Mixer"),
    ("DJ Kitchen Speaker", "DJ Speaker"),
    ("Crate Biohazard", "Biohazard Crate"),
    ("Club Speaker DJ", "DJ Club Speaker"),
    ("Club Speaker Medical", "Medium Club Speaker"),
    ("Club Speaker Large", "Large Club Speaker"),
    ("Club Speaker Small", "Small Club Speaker"),
    ("TV Checkpoint", "MeTV Checkpoint"),
    ("Vending Machine Coffee", "Coffee Vending Machine"),
    ("Door Maintenance", "Maintenance Door"),
    ("Meth Tray", "Meth Drying Tray"),
    ("Chain-Link Fence Gate Left", "Left Chain-Link Gate"),
    ("Chain-Link Fence Gate Right", "Right Chain-Link Gate"),
    ("Chain-Link Gate Left", "Left Chain-Link Gate"),
    ("Chain-Link Gate Right", "Right Chain-Link Gate"),
    ("Chain-Link Fence Gate Post", "Chain-Link Gate Post"),
    ("Chain-Link Fence Gate", "Chain-Link Gate"),
    ("Hot Tub Covered", "Covered Hot Tub"),
    ("For Sale Tri", "For Sale Sign"),
    ("Funfair Zoltan", "Zoltan Fortune Teller"),
    ("Large Gold Alt", "Large Gold"),
    ("Horo Box", "Cardboard Box"),
    ("Mask Motocross Trip", "Patterned Motocross Mask"),
    ("Mask Spec Ops Trip", "Patterned Spec Ops Mask"),
    ("Mask Motocross", "Motocross Mask"),
    ("Mask Spec Ops", "Spec Ops Mask"),
    ("Bush Monstera Medical", "Medium Monstera"),
    ("Missile Long", "Long Missile"),
    ("Missile Short", "Short Missile"),
    ("Headphones DJ", "DJ Headphones"),
    ("Microphone DJ", "DJ Microphone"),
    ("Club Laptop DJ", "DJ Laptop"),
    ("Laptop DJ", "DJ Laptop"),
    ("Security Panel Deactivated", "Deactivated Security Panel"),
    ("Hanger Sprinkler", "Hangar Sprinkler"),
    ("TV Flat Screen", "Flat TV Screen"),
    ("TV Flat", "Flat TV"),
    ("Fence Seg", "Fence Section"),
    ("Furniture Coats", "Fur Coats"),
    ("Furniture Jacket", "Fur Jacket"),
    ("Residential Fence Left Gate", "Left Residential Fence Gate"),
    ("Residential Fence Right Gate", "Right Residential Fence Gate"),
    ("Trophy Comma Club", "Comma Club Trophy"),
    ("Casino Three Card Poker", "Three Card Poker"),
    ("GTA Plus Floor Round", "GTA Plus Round Floor"),
    ("Wasteland Pit Stop Animated", "Animated Wasteland Pit Stop"),
    ("Sci-Fi Lights Set", "Sci-Fi Lights"),
    ("VIP Lights Ceiling", "VIP Ceiling Light"),
    ("VIP Lights Floor", "VIP Floor Light"),
    ("Speaker Wall", "Wall Speaker"),
    ("Spool Copper", "Copper Spool"),
    ("Set Equipment LSD", "LSD Equipment"),
    ("Warehouse Back Room Set", "Warehouse Back Room"),
    ("Lift Lights", "Elevator Lights"),
    ("Concrete Decals Basic", "Basic Concrete Decals"),
    ("Bits And Bobs", "Bits and Bobs"),
    ("Crate Explosive", "Explosive Crate"),
    ("Strip Long Light", "Long Strip Light"),
    ("Door Booth Left", "Left Booth Door"),
    ("Door Booth Right", "Right Booth Door"),
    ("Residential PC Tower", "PC Tower"),
    ("Tinsel Avenger", "Avenger Tinsel"),
    ("Attach Geom Lighting Hangar", "Hangar Lighting"),
    ("Flashlight Deluxe", "Deluxe Flashlight"),
    ("Figure Alien", "Alien Figure"),
    ("Figure Beast", "Beast Figure"),
    ("Figure Impotent Rage", "Impotent Rage Figure"),
    ("Figure Pogo", "Pogo Figure"),
    ("Figure Sasquatch", "Sasquatch Figure"),
    ("Figure Princess Robot Bubblegum", "Princess Robot Bubblegum Figure"),
    ("Figure Republican Space Ranger Commander", "Republican Space Ranger Commander Figure"),
    ("Figure Republican Space Ranger", "Republican Space Ranger Figure"),
    ("Plastic Stacked Bins", "Stacked Plastic Bins"),
    ("Metro Pole Left", "Left Metro Pole"),
    ("Metro Pole Right", "Right Metro Pole"),
    ("Station Metro Pole", "Metro Station Pole"),
    ("Abstract Mansion", "Abstract Man"),
    ("Neon Barracho", "Barracho Neon"),
    ("Neon Blarneys", "Blarneys Neon"),
    ("Flower Display White", "White Flower Display"),
    ("Carrier Reflect", "Carrier Reflection"),
    ("DJ Set West Beach", "West Beach DJ Set"),
    ("Bag Record Crate", "Record Crate Bag"),
    ("Bowl Ornate", "Ornate Bowl"),
    ("Plate Large", "Large Plate"),
    ("Plate Small", "Small Plate"),
    ("Bed Mess", "Messy Bed"),
)
# Words that already say the thing is trash, so a leading "Rubbish" adds nothing.
TRASH_WORDS = {
    "trash", "bag", "wreck", "wreckage", "pile", "garbage", "junk", "debris", "litter",
    "rubbish", "scrap", "flotsam",
}


def fix_phrases(text: str) -> str:
    for old, new in PHRASE_FIXES:
        text = re.sub(rf"\b{old}\b", new, text)
    def swap_amount(match):
        amount = match.group(2).replace("-", " ")
        return f"{amount} {match.group(3)} {match.group(1)}"

    text = re.sub(
        r'\b(Chip|Plaque|Barbell|Trophy|Beer Bottle) (\d+(?:-Thousand)?)-((?:Dollar|Kilogram|Million|Year|Race|Ounce))\b',
        swap_amount,
        text,
    )
    text = re.sub(r'\b(\d+)-Thousand-', r'\1 Thousand ', text)
    text = re.sub(r'\b(\d+)-(Dollar|Kilogram|Million|Year|Race|Ounce)\b', r'\1 \2', text)
    words = text.split()
    if words == ["Swag", "Electronic"]:
        return "Electronics"
    if words == ["Swag", "Medical"]:
        return "Medicine"
    if words and words[0] == "Swag":
        words = words[1:]
    if len(words) > 1 and words[0] == "Set" and words[1] in {"Dystopian", "Sci-Fi", "Waste"}:
        words = words[1:]
    if len(words) > 1 and words[0] == "Crate":
        words = [*words[1:], "Crate"]
    if len(words) > 1 and words[-1] == "Damaged":
        words = ["Damaged", *words[:-1]]
    if len(words) >= 2 and words[-2:] == ["Bed", "Mess"]:
        words = [*words[:-2], "Messy", "Bed"]
    if words == ["Vase", "Dead"]:
        return "Dead Flowers"
    if words == ["Vase", "Fresh"]:
        return "Fresh Flowers"
    if words == ["Rose", "Vase", "Dead"]:
        return "Dead Roses"
    if len(words) >= 2 and words[-1] == "Ornate":
        words = [*words[:-2], "Ornate", words[-2]]
    if words == ["Rubbish", "Pile"]:
        return "Rubbish Pile"
    if words == ["Rubbish", "Truck"]:
        return "Garbage Truck"
    if len(words) > 1 and words[0] == "Litter" and words[1] != "Picker":
        words = words[1:]
    if len(words) > 1 and words[0] == "Rubbish":
        rest = words[1:]
        if any(w.lower() in TRASH_WORDS for w in rest):
            words = rest
        else:
            words[0] = "Junk"
    return " ".join(words)


def split_compound_word(word: str) -> str:
    lw = word.lower()
    if lw in COMPOUND_WORDS:
        return COMPOUND_WORDS[lw]
    if lw in PROTECTED_WORDS or len(lw) <= 5:
        return word.capitalize()

    # A place name or a brand stays in PROTECTED_WORDS so it is not cut apart.
    segmented = segment_known(lw)
    if segmented and " " in segmented:
        return segmented

    for seg in SAFE_SEGMENTS:
        if len(seg) < 3:
            continue
        if lw.startswith(seg) and len(lw) > len(seg):
            rest = lw[len(seg):]
            if rest in SAFE_SEGMENTS or rest in PROTECTED_WORDS:
                return f"{seg.capitalize()} {rest.capitalize()}"
        if lw.endswith(seg) and len(lw) > len(seg):
            prefix = lw[:-len(seg)]
            if prefix in SAFE_SEGMENTS or prefix in PROTECTED_WORDS:
                return f"{prefix.capitalize()} {seg.capitalize()}"

    return word.capitalize()


# Casino arcade cabinets. The model prefix is only the room, so the label uses the
# game's name. Degenatron is a made-up brand, and that shell stays Arcade Cabinet.
ARCADE_GAMES = {
    "claw": "Claw Machine",
    "collect": "Collectible",
    "dege": "Arcade Cabinet",
    "degenatron": "Arcade Cabinet",
    "drone": "Drone",
    "fortune": "Fortune Teller",
    "gun": "Light Gun",
    "invade": "Invade and Persuade",
    "jukebox": "Jukebox",
    "love": "Love Professor",
    "monkey": "Space Monkey",
    "pene": "Penetrator Arcade",
    "penetrator": "Penetrator Arcade",
    "race": "Race and Chase",
    "space": "Space Shooter",
    "street": "Street Crimes",
    "wizard": "Wizard's Ruin",
    "wpngun": "Light Gun",
}
LOVE_BUTTON = {
    "burn": "Burn", "clam": "Clammy", "cold": "Cold", "flush": "Flush", "gett": "Getting",
    "hot": "Hot", "ice": "Ice", "sizz": "Sizzle", "thaw": "Thaw", "warm": "Warm",
}


def arcade_english(model: str):
    if model.startswith("ch_prop_arcade_"):
        rest = model[len("ch_prop_arcade_"):]
    elif model.startswith("ch_prop_arc_"):
        rest = model[len("ch_prop_arc_"):]
    else:
        return None
    tokens = []
    for token in rest.split("_"):
        if not token or token == "uv" or re.fullmatch(r"\d+[a-z]*|[a-z]\d+|[a-z]", token):
            continue
        tokens.append(token)
    if not tokens or tokens[0] not in ARCADE_GAMES:
        return None
    if "btn" in tokens:
        state = next((LOVE_BUTTON[token] for token in tokens if token in LOVE_BUTTON), "")
        return f"Love Button {state}".strip()
    extras = []
    for token in tokens[1:]:
        if token == "plush":
            return "Plush Toy"
        if token in ("screen", "scrn"):
            word = "Screen"
        elif token in ("wire", "coin", "door", "bird", "bike", "car", "truck", "off"):
            word = token.capitalize()
        else:
            continue
        if word not in extras:
            extras.append(word)
    return " ".join([ARCADE_GAMES[tokens[0]], *extras])


CHECKPOINT_BRANDS = {
    "flow": "Flow",
    "jackal": "Jackal",
    "metv": "MeTV",
    "raine": "Raine",
    "shark": "Shark",
    "sprunk": "Sprunk",
}


def checkpoint_english(model: str):
    """Air-race checkpoints. single is one pylon, b is the two-pylon gate."""
    if not model.startswith("ar_prop_ig_"):
        return None
    rest = model[len("ar_prop_ig_"):]
    if rest.startswith("cp_"):
        return "Loop Checkpoint" if rest.startswith("cp_loop") else "Checkpoint"
    brand, _, tail = rest.partition("_cp_")
    if not tail or brand not in CHECKPOINT_BRANDS:
        return None
    body = tail.replace("_l2", "").replace("l2", "")
    if "single" in tail:
        shape = "Pylon"
    elif body in ("", "b"):
        shape = "Gate"
    else:
        shape = ""
    return f"{CHECKPOINT_BRANDS[brand]} Checkpoint {shape}".strip()


def cloud_english(model: str):
    """Sky cloud hats. altitude is the alto layer, and med is its density."""
    if not model.startswith("cloudhat_"):
        return None
    parts = []
    for token in model[len("cloudhat_"):].split("_"):
        token = re.sub(r"\d+", "", token)
        if not token or token == "test" or re.fullmatch(r"[a-f]", token):
            continue
        parts.append(token)
    if not parts:
        return "Cloud"
    kind, extra = parts[0], parts[1] if len(parts) > 1 else ""
    if kind == "altitude":
        density = {"heavy": "Heavy", "light": "Light", "med": "Medium", "vlight": "Very Light"}.get(extra, "")
        return f"{density} Alto Cloud".strip()
    if kind == "altostatus":
        return "Altostratus Cloud"
    if kind == "animsoft":
        return "Soft Animated Cloud"
    if kind == "anim":
        return "Animated Cloud"
    if kind == "fast":
        return "Fast Cloud"
    names = {
        "cirrocumulus": "Cirrocumulus Cloud",
        "cirrus": "Cirrus Cloud",
        "clear": "Clear Sky",
        "cloudy": "Cloud Base" if extra == "base" else "Cloudy Sky",
        "contrails": "Contrails",
        "fog": "Fog",
        "horizon": "Horizon Cloud",
        "nimbus": "Nimbus Cloud",
        "puff": "Old Puff Cloud" if extra == "old" else "Puff Cloud",
        "rain": "Rain Cloud",
        "shower": "Shower Cloud",
        "snowy": "Snow Cloud",
        "stormy": "Storm Cloud",
        "stratocumulus": "Stratocumulus Cloud",
        "stripey": "Striped Cloud",
        "wispy": "Wispy Cloud",
    }
    return names.get(kind, "Cloud")


def mapmarker_english(model: str):
    """Neighborhood map pins. The number is only which pin it is."""
    places = {
        "elburroheight": "El Burro Heights", "elburroheights": "El Burro Heights",
        "downtn": "Downtown", "vine": "Vinewood", "vinewood": "Vinewood",
        "west": "West", "lsia": "LSIA", "del": "Del", "perro": "Perro",
        "cypressflats": "Cypress Flats", "elysianisland": "Elysian Island",
        "lapuerta": "La Puerta", "murrietaheights": "Murrieta Heights",
        "la": "La", "puerta": "Puerta",
    }
    for prefix in ("ex_mapmarker_", "imp_mapmarker_"):
        if not model.startswith(prefix):
            continue
        rest = re.sub(r"^\d+_", "", model[len(prefix):])
        rest = re.sub(r"_\d+[a-z]?$", "", rest)
        parts = [places.get(token, token.capitalize()) for token in rest.split("_") if token]
        return " ".join(parts) if parts else None
    return None


def restaurant_english(model: str):
    """Burger Shot and Cluckin' Bell props. bs and cb are the restaurants."""
    brands = (
        ("prop_food_bs_", "Burger Shot"),
        ("prop_food_cb_", "Cluckin' Bell"),
    )
    items = {
        "bshelf": "Shelf", "burg": "Burger", "burger": "Burger", "chips": "Fries",
        "coffee": "Coffee", "cups": "Cups", "juice": "Juice", "soda": "Soda",
        "tray": "Tray", "bag": "Bag", "nugets": "Nuggets", "donuts": "Donuts",
    }
    for prefix, brand in brands:
        if not model.startswith(prefix):
            continue
        item = re.sub(r"\d+[a-z]*$", "", model[len(prefix):].split("_", 1)[0])
        thing = items.get(item)
        if thing:
            return f"{brand} {thing}"
        return None
    return None


def rubble_english(model: str):
    """Cutscene rubble piles. The trailing letter is only a variant."""
    if not model.startswith("cs_x_") or model.endswith("rubweed"):
        return None
    match = re.fullmatch(r"(?:rub)?(lrg|med|sml|wee)(?:sml)?[a-e]", model[len("cs_x_"):])
    if not match:
        return None
    size = {"lrg": "Large", "med": "Medium", "sml": "Small", "wee": "Tiny"}[match.group(1)]
    return f"{size} Rubble"


# v_res furniture glues a set code (m, md, mb) onto the object. The tail is the name.
RES_TAILS = {
    "chopboard": "Chopping Board",
    "cofcup": "Coffee Cup",
    "cofcupdirt": "Dirty Coffee Cup",
    "consolemod": "Modern Console",
    "consolemove": "Console Move",
    "consoletrad": "Traditional Console",
    "exball": "Exercise Ball",
    "bedlamp": "Bedside Lamp",
    "bedtable": "Bedside Table",
    "platelrg": "Large Plate",
    "platesml": "Small Plate",
    "bowlornate": "Ornate Bowl",
    "bronzvase": "Bronze Vase",
    "bathpot": "Bath Pot",
    "planttongue": "Plant Tongue",
    "sonbed": "Son Bed",
    "soncabinet": "Son Cabinet",
    "towelfld": "Folded Towel",
    "potpouri": "Potpourri",
    "sidetblemod": "Modern Side Table",
    "tblelampmod": "Modern Table Lamp",
    "vasechinese": "Chinese Vase",
}


def residential_tail(tail: str) -> str:
    """English for a furniture name after its set code is removed, or nothing."""
    global DICT_WORDS
    if DICT_WORDS is None:
        DICT_WORDS = dictionary_words()
    if tail in RES_TAILS:
        return RES_TAILS[tail]
    if tail in EXTRA_WORDS and EXTRA_WORDS[tail]:
        return EXTRA_WORDS[tail]
    if tail in COMPOUND_WORDS:
        return COMPOUND_WORDS[tail]
    if tail in ABBR_MAP and ABBR_MAP[tail]:
        return ABBR_MAP[tail]
    if tail in DICT_WORDS or tail in PROTECTED_WORDS:
        return show_token(tail)
    glued = split_glued(tail)
    if glued:
        return glued
    segmented = segment_known(tail)
    if segmented and " " in segmented:
        return segmented
    return ""


def peel_residential_set(token: str) -> str:
    """Drop a glued m / md / mb set code when the rest is a real object name.

    The shortest code wins, so mbowl is Bowl. mb + owl is only used when the
    single m does not leave a word, as in mbbed. A real word such as milk stays
    whole: its tail ilk is also a word.
    """
    global DICT_WORDS
    if DICT_WORDS is None:
        DICT_WORDS = dictionary_words()
    low = token.lower()
    if low in DICT_WORDS or low in PROTECTED_WORDS or low in COMPOUND_WORDS or low in EXTRA_WORDS:
        return ""
    best = ""
    best_len = 99
    for prefix in ("m", "md", "mb"):
        if not low.startswith(prefix) or len(low) <= len(prefix) + 2:
            continue
        label = residential_tail(low[len(prefix):])
        if label and len(prefix) < best_len:
            best = label
            best_len = len(prefix)
    return best


def clean_and_translate(raw_line: str) -> str:
    line = raw_line.strip()
    if not line:
        return ""
    model_name = line.split("=")[0].strip() if "=" in line else line
    named = (
        arcade_english(model_name)
        or checkpoint_english(model_name)
        or cloud_english(model_name)
        or rubble_english(model_name)
        or restaurant_english(model_name)
        or mapmarker_english(model_name)
    )
    if named:
        return f"{model_name} = {named}"

    exact_overrides = {
        "prop_bench_01a": "Park Bench",
        "prop_aircon_s_06a": "Air Conditioner",
        "prop_byard_pipe_01": "Boatyard Pipe",
        "prop_elecbox_17_cr": "Electrical Box",
        "prop_muster_wboard_01": "Muster Whiteboard",
        "prop_paint_stepl02": "Paint Stepladder",
        "prop_prop_tree_01": "Tree",
        "prop_scafold_05a": "Scaffold",
        "prop_soap_disp_01": "Soap Dispenser",
        "prop_turnstyle_01": "Turnstile",
        "p_cs_cuffs_02_s": "Handcuffs",
        "p_oil_pjack_02_frg_s": "Oil Pump Jack",
        "ch1_04b_vinegrapes_01": "Vine Grapes",
        "w_pi_pistolmk2_camo1": "Pistol Mk II Camo",
        "ar_prop_ar_bblock_huge_01": "Barrier Block",
        "sum_mpapyacht_bar1_shell": "Yacht Bar Shell",
        "ex_mapmarker_11_elysian_island_3": "Map Marker Elysian Island",
        "ch_prop_ch_bay_elev_door": "Bay Elevator Door",
        "ba_prop_battle_champ_01": "Battle Champagne",
        "prop_ic_10": "Icon",
        "bkr_prop_fakeid_cd_01a": "CD",
        "ch_prop_arc_love_btn_clam": "Love Button Clammy",
        "m23_2_prop_m32_xmaxtree_l_01a": "Large Christmas Tree",
        "m23_2_prop_m32_xmaxtree_m_01a": "Medium Christmas Tree",
        "m23_2_prop_m32_xmaxtree_s_01a": "Small Christmas Tree",
        "dt_additions_po1_fiz_hd": "Port Decal",
        "lr2_prop_ibi_01": "Rugby Ball",
        "lr2_prop_ibi_02": "Goalpost",
        "xm3_prop_xm3_lsd_appar_01a": "LSD Apparatus",
        "xm3_prop_xm3_lsd_appar_02a": "Flask Stand",
        "xm3_prop_xm3_lsd_appar_03a": "Separatory Funnel",
        "xm3_prop_xm3_bdl_meth_01a": "Phosphoric Acid",
        "m24_1_mp2024_01_additions_delperro": "Del Perro Bail Office",
        "m24_1_mp2024_01_additions_davis": "Davis Bail Office",
        "m24_1_mp2024_01_additions_missionrow": "Mission Row Bail Office",
        "m24_1_mp2024_01_additions_paletobay": "Paleto Bay Bail Office",
        "m24_1_mp2024_01_additions_vinewood": "Vinewood Bail Office",
        "xm_prop_agt_cia_door_el_l": "Left Elevator Door",
        "xm_prop_agt_cia_door_el_r": "Right Elevator Door",
        "xm_prop_agt_cia_door_el_02_l": "Left Elevator Door",
        "xm_prop_agt_cia_door_el_02_r": "Right Elevator Door",
        "xm_prop_agt_door_01": "Bunker Door",
        "v_ret_wind2": "Window",
        "v_ret_hd_hooks_": "Coat Stand",
        "v_ret_hd_prod1_": "Hair Product",
        "v_ret_hd_prod2_": "Hair Product",
        "v_ret_hd_prod3_": "Hair Product",
        "v_ret_hd_prod4_": "Hair Product",
        "v_ret_hd_prod5_": "Hair Product",
        "v_ret_hd_prod6_": "Hair Product",
        "v_ret_hd_unit1_": "Display Unit",
        "v_ret_hd_unit2_": "Display Unit",
        "v_ret_gc_ear01": "Ear Protection",
        "v_ret_gc_ear02": "Ear Protection",
        "v_ret_gc_ear03": "Ear Protection",
        "v_ret_gc_mags": "Gun Mags",
        "v_ret_fh_fry02": "Frying Pan",
        "prop_skid_box_01": "Cardboard Box",
        "prop_skid_box_02": "Open Cardboard Box",
        "prop_skid_box_03": "Cardboard Boxes",
        "prop_skid_box_04": "Open Crate",
        "prop_skid_box_05": "Open Cardboard Box",
        "prop_skid_box_06": "Flat Cardboard",
        "prop_skid_box_07": "Cardboard Boxes",
        "prop_choc_ego": "Ego Chaser",
        "prop_choc_meto": "Meteorite",
        "prop_choc_pq": "Chocolate",
        "v_ret_csr_signa": "Showroom Sign A",
        "v_ret_csr_signb": "Showroom Sign B",
        "v_ret_csr_signc": "Showroom Sign C",
        "v_ret_csr_signd": "Showroom Sign D",
    }
    if model_name in exact_overrides:
        return f"{model_name} = {exact_overrides[model_name]}"

    phrases = (
        ("prop_vend_soda", "Soda Machine"),
        ("prop_hotdogstand", "Hot Dog Stand"),
        ("prop_tool_broom", "Broom"),
        ("prop_bin_", "Trash Bin"),
        ("prop_atm", "ATM"),
        ("prop_amb_40oz", "Malt Liquor Bottle"),
    )
    for prefix, phrase in phrases:
        if model_name.startswith(prefix):
            return f"{model_name} = {phrase}"

    cleaned = model_name.lower()

    for _ in range(4):
        changed = False
        for p in PREFIXES:
            if cleaned.startswith(p) and len(cleaned) > len(p):
                cleaned = cleaned[len(p):]
                changed = True
                break
        if not changed:
            stripped = LEADING_CODES.sub("", cleaned)
            if stripped != cleaned and len(stripped) > 1:
                cleaned = stripped
                changed = True
        new_cleaned = re.sub(r'^(?:m\d{2,3}|ch\d+|dt\d+|bh\d+|kt\d+|po\d+|sc\d+|sm\d+|ss\d+|vb\d+|hw\d+|id_\d+|id\d+|v_\d+)_', '', cleaned)
        if new_cleaned != cleaned and len(new_cleaned) > 1:
            cleaned = new_cleaned
            changed = True
        if not changed:
            break

    suffix_patterns = [
        r'_(?:slod\d*|lod\d*|dslod|col\d*|colopen|proxy|pxy|dummy|dmy|root\d*|skin\d*|frag|anim|mesh|ref|shad|shadow)$',
        r'_(?:\d+[a-z]{0,2}|[a-z]\d+)$',
        r'_(?:0l|0r|l1|l2|l3|r1|r2|r3|h1|h2|s1|s2|s3|p1|p2|cr\d*|tu|sf|wl|uv|ns|em|emi)$',
    ]
    for _ in range(4):
        prev = cleaned
        for pat in suffix_patterns:
            if re.search(r'_\d+k?(?:dollar|mil|kg|oz|yo|races)$', cleaned):
                continue
            candidate = re.sub(pat, '', cleaned)
            if len(candidate) >= 2:
                cleaned = candidate
        if cleaned == prev:
            break

    cleaned = cleaned.strip('_')
    tokens = [t for t in cleaned.split('_') if t]

    if len(tokens) > 1 and tokens[-1] in {'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 's', 'm', 'p', 'w', 'x', 'y', 'z'}:
        tokens.pop()
    # _move / _replace is the physics copy of a static residential prop.
    if len(tokens) > 1 and tokens[-1] in {"replace", "replaced"}:
        tokens.pop()
    if len(tokens) > 1 and tokens[-1] == "move" and model_name.startswith("v_res_"):
        tokens.pop()
    if len(tokens) > 1 and tokens[-1] in {'l', 'r'}:
        earlier = " ".join(tokens[:-1])
        if any(k in earlier for k in ['door', 'gate', 'window', 'win', 'elev', 'lift', 'shutter', 'blind', 'side', 'wing', 'mirror', 'tyre', 'wall', 'sign', 'chicane', 'pit']):
            tokens[-1] = 'Left' if tokens[-1] == 'l' else 'Right'
        else:
            tokens.pop()

    words = []
    for idx, tok in enumerate(tokens):
        tok_clean = re.sub(r'(?:0\d+[a-z]*|\d{2,}[a-z]*)$', '', tok)
        if len(tok_clean) < 2:
            tok_clean = tok
        if tok_clean.isdigit():
            continue
        if tok_clean == "3cardpoker":
            words.append("Three Card Poker")
            continue
        valued = re.fullmatch(r'(\d+)(k?)(dollar|mil|kg|oz|yo|races)', tok_clean)
        if valued and (valued.group(2) == "" or valued.group(3) == "dollar"):
            number, kilo, unit = valued.groups()
            label = {
                "dollar": "Dollar", "mil": "Million", "kg": "Kilogram",
                "oz": "Ounce", "yo": "Year", "races": "Race",
            }[unit]
            words.append(f"{number}-Thousand-{label}" if kilo else f"{number}-{label}")
            continue

        if tok == "6bottles":
            words.append("Six Bottles")
            continue
        if tok in {"1socket", "2socket"}:
            words.append("Single Socket" if tok.startswith("1") else "Double Socket")
            continue
        if model_name.startswith("v_ret_ta_") and re.fullmatch(r"mag\d*", tok):
            words.append("Magazine")
            continue
        if model_name.startswith("v_serv_bs_"):
            if tok == "cond":
                words.append("Hair Conditioner")
                continue
            pack = re.fullmatch(r"(foam|gel)(?:x(\d+)|\d*)", tok)
            if pack:
                kind = "Shaving Foam" if pack.group(1) == "foam" else "Hair Gel"
                words.append(f"{kind} {pack.group(2)}-Pack" if pack.group(2) else kind)
                continue
        if tok_clean == 'off':
            words.append('Off' if idx > 0 and idx == len(tokens) - 1 else 'Office')
            continue
        if tok_clean in {'l', 'r'} and idx > 0 and any(
            k in " ".join(tokens[:idx]) for k in ['door', 'gate', 'elev', 'lift', 'side', 'wing', 'wall', 'sign', 'tyre']
        ):
            words.append('Left' if tok_clean == 'l' else 'Right')
            continue
        base = re.sub(r'^\d+', '', tok_clean)
        base = re.sub(r'\d+$', '', base)
        # On the carrier, hang1 is a hangar. A tunnel hang lamp is a hanging lamp.
        if "mph_hang" in model_name and re.fullmatch(r"hang\d*", base):
            words.append("Hangar")
            continue
        size = ""
        sized = re.fullmatch(r'(.+?)(\d+x)', base)
        if sized and sized.group(1):
            base = sized.group(1)
            size = sized.group(2)
        if model_name.startswith("v_11_"):
            abb = abattoir_name(base)
            if abb:
                words.append(abb)
                continue
        piece = translate_token(base)
        # Mchopboard is the set code stuck to the object. A dictionary word
        # such as Milk matches its token too, and peel_residential_set leaves
        # those alone.
        if model_name.startswith("v_res_") and piece and " " not in piece and piece.lower() == base.lower():
            peeled = peel_residential_set(base)
            if peeled:
                piece = peeled
        if piece:
            words.append(piece)
        if size:
            words.append(size)

    dedup_words = []
    for w in words:
        for sub_w in w.split():
            if len(sub_w) == 1:
                continue
            if re.fullmatch(r'\d+x', sub_w, re.I):
                pass
            elif re.fullmatch(r'(?:\d+[a-z]{0,2}|[a-z]\d+[a-z]?|0[lr])', sub_w, re.I):
                continue
            if not dedup_words or dedup_words[-1].lower() != sub_w.lower():
                dedup_words.append(sub_w)

    final_english = fix_phrases(polish_english(" ".join(dedup_words)))
    # mb is the master bedroom only inside those interiors. On props it is a military set.
    if final_english and "Master Bedroom" in final_english and "master_bedroom" not in model_name:
        if not re.search(r"int_.*mb", model_name):
            final_english = re.sub(r"\bMaster Bedroom\b", "", final_english)
            final_english = re.sub(r" +", " ", final_english).strip()
    if not final_english:
        return ""
    if re.search(r'(^|_)(s?lod)(\d|$|_)', model_name) or model_name.endswith("lod"):
        return ""

    return f"{model_name} = {final_english}"


def main():
    if not os.path.exists(INPUT_FILE):
        print(f"未找到输入文件: {INPUT_FILE}")
        return

    seen = {}
    order = []
    with open(INPUT_FILE, "r", encoding="utf-8") as fin:
        for line in fin:
            name = line.strip()
            if not name or name.startswith("#") or name.startswith(";"):
                continue
            name = name.split("=", 1)[0].strip()
            if not name:
                continue
            res = clean_and_translate(name)
            if not res or " = " not in res:
                continue
            _, english = res.split(" = ", 1)
            english = fix_phrases(polish_english(english))
            if not english:
                continue
            if name not in seen:
                order.append(name)
            seen[name] = english

    with open(OUTPUT_FILE, "w", encoding="utf-8") as fout:
        fout.write(HEADER)
        fout.write("\n")
        for spawn in order:
            fout.write(f"{spawn} = {seen[spawn]}\n")

    print(f"转换完成！共 {len(order)} 条，已保存至 {OUTPUT_FILE}")


if __name__ == "__main__":
    main()
