// Written with the wardrobe: icon cells, then what each category holds.
static const int32 WearIcons=109;
struct FSpireGarb { const TCHAR* File; const TCHAR* Name; int32 Rarity, Icon; };
static const FSpireGarb Garb_top[]={{TEXT("hoodie"),TEXT("HOODIE"),0,0},{TEXT("henley"),TEXT("HENLEY"),0,5},{TEXT("tee"),TEXT("TEE"),0,10},{TEXT("muscle"),TEXT("MUSCLE TEE"),1,15}};
static const FSpireGarb Garb_pants[]={{TEXT("stripe"),TEXT("SIDE STRIPE"),0,20},{TEXT("cargo"),TEXT("CARGO"),0,24},{TEXT("ripped"),TEXT("RIPPED"),1,28},{TEXT("pleated"),TEXT("PLEATED"),2,32}};
static const FSpireGarb Garb_shoes[]={{TEXT("runner"),TEXT("RUNNERS"),0,36},{TEXT("hightop"),TEXT("HIGH TOPS"),1,40},{TEXT("boot"),TEXT("PLATFORM BOOTS"),2,44}};
static const FSpireGarb Garb_hair[]={{TEXT("curtain"),TEXT("CURTAIN"),0,48},{TEXT("buzz"),TEXT("BUZZ"),0,53},{TEXT("spiked"),TEXT("SPIKED"),1,58},{TEXT("tied"),TEXT("TIED UP"),1,63},{TEXT("wolf"),TEXT("WOLF CUT"),2,68}};
static const FSpireGarb Garb_mask[]={{TEXT(""),TEXT("NO MASK"),0,73},{TEXT("crow"),TEXT("NIGHT CROW"),2,73},{TEXT("hound"),TEXT("IRON HOUND"),2,76},{TEXT("horse"),TEXT("GHOST STALLION"),3,79},{TEXT("moon"),TEXT("MOON EATER"),4,82},{TEXT("saint"),TEXT("BROKEN SAINT"),5,85}};
static const FSpireGarb Garb_glasses[]={{TEXT(""),TEXT("NO GLASSES"),0,88},{TEXT("shades"),TEXT("SHADES"),0,88},{TEXT("round"),TEXT("TWO-TONE ROUNDS"),1,91},{TEXT("visor"),TEXT("VISOR"),2,94}};
static const FSpireGarb Garb_dagger[]={{TEXT("ruby_sapphire"),TEXT("RUBY AND SAPPHIRE"),0,97},{TEXT("pearl_rose"),TEXT("PEARL AND ROSE"),1,98},{TEXT("ember_ice"),TEXT("EMBER AND ICE"),1,99},{TEXT("blood_bone"),TEXT("BLOOD AND BONE"),2,100},{TEXT("mint_violet"),TEXT("MINT AND VIOLET"),3,101},{TEXT("gold_onyx"),TEXT("GOLD AND ONYX"),4,102},{TEXT("set_pawnshop"),TEXT("PAWNSHOP SET"),0,103},{TEXT("set_chrome"),TEXT("CHROME TAILOR SET"),1,104},{TEXT("set_neon"),TEXT("NEON STITCH SET"),2,105},{TEXT("set_cathedral"),TEXT("CATHEDRAL SET"),3,106},{TEXT("set_crows"),TEXT("MURDER OF CROWS SET"),4,107},{TEXT("set_final"),TEXT("THE FINAL CUT SET"),5,108}};
struct FSpireRack { const TCHAR* Kind; const TCHAR* Name; const FSpireGarb* Garbs; int32 Many, Colours; const TCHAR* Dyes[5]; };
static const FSpireRack Racks[7]={
{TEXT("top"),TEXT("TOP"),Garb_top,4,5,{TEXT("black"),TEXT("oxblood"),TEXT("olive"),TEXT("navy"),TEXT("bone")}},
{TEXT("pants"),TEXT("PANTS"),Garb_pants,4,4,{TEXT("black"),TEXT("denim"),TEXT("sand"),TEXT("white")}},
{TEXT("shoes"),TEXT("SHOES"),Garb_shoes,3,4,{TEXT("grey"),TEXT("black"),TEXT("red"),TEXT("gold")}},
{TEXT("hair"),TEXT("HAIR"),Garb_hair,5,5,{TEXT("black"),TEXT("silver"),TEXT("honey"),TEXT("crimson"),TEXT("sapphire")}},
{TEXT("mask"),TEXT("MASK"),Garb_mask,6,3,{TEXT("")}},
{TEXT("glasses"),TEXT("GLASSES"),Garb_glasses,4,3,{TEXT("")}},
{TEXT("dagger"),TEXT("WEAPONS"),Garb_dagger,12,1,{TEXT("")}},
};
// Swatches: two tones for each colour of a category, then for each mask, pair of glasses and set of blades.
static const uint32 Swatch[4][5][2]={{{0x26242e,0x3a3846},{0x6e1c2a,0x8c2c3a},{0x4c5636,0x646f48},{0x22305e,0x33447c},{0xd8cfbc,0xece4d4}},{{0x232430,0xcfe0e8},{0x3e5c86,0xd8c898},{0xa08a68,0xf4ead0},{0xd8d8e0,0xc83048}},{{0xaab4c2,0xeef2f6},{0x2a2832,0xe8e4ec},{0xb82a3c,0xf4f0ec},{0xc89a3c,0xfff4d8}},{{0x1d1a24,0x4a4760},{0xb8bccc,0xf0f4ff},{0xa86a28,0xf0c070},{0x8a1c30,0xe8506a},{0x1e3a8a,0x6a9af0}},};
static const uint32 MaskTone[6][3][2]={{},{{0x2a2440,0xff3a58},{0xe8e4f0,0x8a4aff},{0x5a1626,0xffb030}},{{0x5a6274,0xff7a2a},{0xd8a848,0xff3a4a},{0x23222c,0xe0304c}},{{0xe8dcc4,0xb060ff},{0x3a2a26,0xff6a1a},{0xd8e8f0,0x40e0ff}},{{0x127a82,0xffe48a},{0x28307a,0xff8ae0},{0xc8502a,0x8affd8}},{{0xf0eaf0,0xffcc50},{0x1e1c28,0xff3a58},{0xf0a0b0,0xffffff}}};
static const uint32 LensTone[4][3][2]={{},{{0xb8d8f0,0xe8eef6},{0x22202c,0xd8dce8},{0xf0b83c,0x2a2430}},{{0xe0304c,0x3a78f0},{0x2a2836,0x2a2836},{0x8cf0c0,0x8cf0c0}},{{0xff3a78,0x2a2836},{0x40e0ff,0xe8ecf4},{0xffb020,0x2a2836}}};
static const uint32 BladeTone[12][2]={{0xe0304c,0x3a78f0},{0xf4f0f6,0xd83a80},{0xd8501c,0xb8f0ff},{0x8c1424,0xf0e4c4},{0x8cf0c0,0x6a2cc0},{0xf0b83c,0x34303e},{0xe0782a,0x2aa0a0},{0xf4f8ff,0x56648c},{0xff3aa0,0x38f0ff},{0xe8304c,0x3a7cff},{0xff3a4a,0xe8e0f0},{0xffd040,0x7a48e8}};
