#include "SpireHeroes.h"
#include "Spire.h"
#include "SpirePaint.h"

const FSpireHeroInfo& SpireHeroInfo(int32 Hero)
{
    static const FSpireHeroInfo Info[SpireHero::Count]={
        {TEXT("REN"),TEXT("LANTERN KEEPER"),TEXT("TWIN HOOK-SICKLES"),{TEXT("FOES YOU DEFEAT RISE AS EMBER"),TEXT("GHOSTS AND FIGHT BESIDE YOU.")},
            TEXT("REEL"),TEXT("HOOK A FOE AND DRAG THEM IN"),TEXT("WAKE"),TEXT("CALL THREE GHOSTS AT ONCE"),
            0xff9238,0xffe0a0,100,4.f, 17,14,88,15,14,false,.9f, 150,720,{3,3,3,2}},
        {TEXT("IONE"),TEXT("STAR NAVIGATOR"),TEXT("ORBITING BRASS RINGS"),{TEXT("RINGS REACH FAR AND CUT ON"),TEXT("THE WAY OUT AND BACK.")},
            TEXT("GATHER"),TEXT("A WELL THAT DRAGS FOES TOGETHER"),TEXT("SCATTER"),TEXT("BLAST EVERYONE NEAR YOU AWAY"),
            0xf4cc6c,0xffffff,105,4.f, 23,16,144,17,16,true,1.05f, 210,400,{2,5,3,2}},
        {TEXT("VERRINE"),TEXT("CONDUCTOR"),TEXT("BATON AND GOLD WIRE"),{TEXT("EACH THIRD HIT STUNS. BOUND"),TEXT("FOES FIGHT THEIR OWN SIDE.")},
            TEXT("BIND"),TEXT("TAKE CONTROL OF THE NEAREST FOE"),TEXT("CRESCENDO"),TEXT("STUN AND STRIKE EVERYONE AROUND"),
            0x44d8bc,0xfff0b0,100,3.9f, 19,14,126,17,17,false,.95f, 420,600,{3,4,3,2}},
        {TEXT("TESSHO"),TEXT("FAN DUELIST"),TEXT("GIANT FOLDING FAN"),{TEXT("EVERY CUT OPENS A SECOND"),TEXT("TIME, A MOMENT LATER.")},
            TEXT("GUST"),TEXT("A WIDE BLADE OF WIND, CUTS ALL"),TEXT("THOUSAND FOLDS"),TEXT("CUT EVERYONE IN SIGHT, DELAYED"),
            0x8cec7a,0xffffff,115,3.8f, 23,15,102,21,20,false,1.1f, 130,660,{4,3,2,4}},
        {TEXT("JUNO"),TEXT("STORM COURIER"),TEXT("IRON GAUNTLETS"),{TEXT("PUNCHES BUILD CHARGE. SEVEN HITS"),TEXT("LOOSE A CHAIN OF LIGHTNING.")},
            TEXT("EXPRESS"),TEXT("FLASH STRAIGHT THROUGH FOES"),TEXT("STORMFRONT"),TEXT("LIGHTNING RAINS ON THE ROOM"),
            0x5cd0ff,0xffffff,100,4.6f, 13,13,74,11,9,false,.8f, 110,600,{2,2,5,2}},
        {TEXT("SABLE"),TEXT("INK PAINTER"),TEXT("BRUSH-SPEAR"),{TEXT("LONG, HEAVY STROKES THAT CUT"),TEXT("THROUGH SHIELDS.")},
            TEXT("SKETCH"),TEXT("PAINT A BEAST THAT CHARGES AHEAD"),TEXT("INK TIDE"),TEXT("A STAMPEDE IN BOTH DIRECTIONS"),
            0xa078ff,0xffd0e0,110,3.7f, 28,16,122,27,29,true,1.2f, 170,660,{5,4,1,4}},
        {TEXT("TAMSIN"),TEXT("THE BROKER"),TEXT("HAND SIGNALS AND COINS"),{TEXT("HITS MARK UP TO THREE FOES. ONE PAYS"),TEXT("FOR YOUR DEATH, AND YOUR MAX HEALTH DROPS.")},
            TEXT("BANG"),TEXT("POINT, AIM, AND HIT FROM FAR AWAY"),TEXT("GOING, GOING, SOLD"),TEXT("GIANT HANDS CLAP SHUT ON EVERY MARK"),
            0xffcf4a,0x9ff4ee,90,4.1f, 15,13,96,14,13,false,.85f, 190,660,{4,5,3,1}},
        {TEXT("BASTIAN"),TEXT("TAILOR'S APPRENTICE"),TEXT("GIANT NEEDLE, LIVING QUILT"),{TEXT("THE QUILT TAKES A HIT FOR YOU. BEATEN"),TEXT("BOSSES LEAVE A PATCH WITH THEIR MOVE.")},
            TEXT("STITCH"),TEXT("RUN A THREAD THROUGH EVERYONE AHEAD"),TEXT("TUCK IN"),TEXT("THE QUILT GROWS AND SLAMS TWICE"),
            0x8fd4ec,0xf4c35a,95,3.8f, 20,16,128,20,19,false,1.05f, 200,700,{4,4,2,3}},
        {TEXT("JAY"),TEXT("HACKER"),TEXT("CODE GLOVES AND TERMINALS"),{TEXT("AFTER EACH BOSS, CHANGE ONE RULE OF THE"),TEXT("RUN. EVERY CHANGE TOUGHENS THE FOES TOO.")},
            TEXT("EXPLOIT"),TEXT("FIND A WEAK SPOT: THE NEXT HIT BREAKS ANY GUARD"),TEXT("ROOT ACCESS"),TEXT("6 SECONDS: SHOTS, TRAPS AND FOES WORK FOR YOU"),
            0x5ff0c0,0xeafff6,95,4.1f, 16,13,98,15,14,false,.9f, 230,900,{3,3,3,2}},
        {TEXT("JAY"),TEXT("FASHIONISTA"),TEXT("TWO DAGGERS AND A PISTOL"),{TEXT("EACH DAGGER LEAVES ITS OWN MARK. NEVER"),TEXT("REPEAT A MOVE: STYLE MAKES YOU HIT HARDER.")},
            TEXT("POCKET SHOT"),TEXT("SPEND MARKS: ONE BURSTS, ONE SLOWS. DAGGERS RELOAD"),TEXT("FINAL CUT"),TEXT("TIME SLOWS, THEN ONE SHOT THROUGH EVERYTHING"),
            0xe0304c,0x7ab0ff,85,4.4f, 13,11,84,12,11,false,.8f, 20,840,{3,4,4,1}},
        {TEXT("JAY"),TEXT("THIRD MOVEMENT"),TEXT("GUITAR AND FLOATING KEYS"),{TEXT("STRIKE WHEN THE RING CLOSES: HITS ON THE"),TEXT("BEAT ARE STRONGER, HITS OFF IT ARE WEAKER.")},
            TEXT("PERCUSSIVE"),TEXT("TAP IN TIME TO SAVE A NOTE FOR THE THIRD HIT"),TEXT("PRESTO"),TEXT("TWO CHORDS, THEN 9 SECONDS OF FASTER, CHAINING HITS"),
            0x8fc4ff,0xfff0c0,95,4.1f, 16,12,100,15,14,false,.9f, 14,840,{3,3,3,2}},
        {TEXT("JAY"),TEXT("ONE MORE REP"),TEXT("A LOADED BARBELL"),{TEXT("EACH PLATE MAKES YOU SLOWER AND STRONGER."),TEXT("WITH THREE, EVERY BLOW BREAKS GUARD.")},
            TEXT("LOAD THE BAR"),TEXT("ADD A PLATE. WITH THREE ON, DROP THE LOT"),TEXT("PERSONAL BEST"),TEXT("THE WHOLE BAR COMES DOWN: A WAVE ALONG THE FLOOR"),
            0xff6a3a,0xffd0a0,120,3.9f, 20,14,98,19,18,false,1.15f, 80,720,{5,3,2,4}},
        {TEXT("JAY"),TEXT("UNMASKED"),TEXT("TALONS AND BROKEN CHAINS"),{TEXT("CATCH A FOE THAT IS ABOUT TO STRIKE AND"),TEXT("IT IS LEFT WIDE OPEN.")},
            TEXT("SEE THROUGH"),TEXT("REVEAL HIDDEN FOES AND READ THE NEXT ATTACK"),TEXT("NOBODY'S MIRROR"),TEXT("12 SECONDS OF WINGS: STRONGER, BUT NO HEALING"),
            0xff4a1a,0xffc0a0,95,4.3f, 13,12,80,12,11,false,.85f, 260,960,{3,2,4,2}},
        {TEXT("JAY"),TEXT("UNANSWERED"),TEXT("A FROZEN BOUQUET"),{TEXT("EVERY HIT YOU TAKE IS CARRIED AND MAKES"),TEXT("YOU STRONGER, FOR A WHILE.")},
            TEXT("CARRY IT"),TEXT("BRACE: THE NEXT BLOW HURTS LESS AND COUNTS TWICE"),TEXT("ALL OF THEM AT ONCE"),TEXT("EVERYTHING YOU CARRY LEAVES AS ICE"),
            0x9fd8f4,0xffffff,110,4.f, 14,12,102,16,15,false,.95f, 170,720,{2,3,3,4}},
        {TEXT("GIL"),TEXT("WIND-UP STRAY"),TEXT("A CRANK WRENCH"),{TEXT("HITS WIND THE SPRING. A TIGHT SPRING"),TEXT("MEANS FASTER HANDS.")},
            TEXT("OVERWIND"),TEXT("A SPINNING LUNGE, LONGER THE MORE YOU ARE WOUND"),TEXT("DEVIL FORM"),TEXT("20 SECONDS AS THE BRASS HOUND"),
            0xffa030,0xfff0c8,100,4.2f, 16,12,88,14,13,false,.95f, 200,1500,{3,2,4,3}},
        {TEXT("SAFFI"),TEXT("FIREWORK MAKER"),TEXT("A LONG FUSE-POLE"),{TEXT("EVERY THIRD HIT BURSTS AND CATCHES"),TEXT("EVERYBODY STANDING CLOSE.")},
            TEXT("LIGHT AND RUN"),TEXT("PLANT A ROCKET THAT LIFTS OFF UNDER FOES"),TEXT("DEVIL FORM"),TEXT("20 SECONDS AS THE GRAND FINALE: EVERY STEP BURSTS"),
            0xff7a3c,0x6ae0ff,90,4.3f, 17,12,112,16,15,false,.95f, 210,1500,{3,4,4,2}},
        {TEXT("DELPHINE"),TEXT("BELLFLOWER DUELIST"),TEXT("TWO GLASS FOILS"),{TEXT("EVERY THIRD HIT RINGS, AND THE RINGING"),TEXT("CUTS AGAIN.")},
            TEXT("GRACE NOTE"),TEXT("STEP THROUGH A FOE. THE CUTS RING OUT BEHIND YOU"),TEXT("LAST WALTZ"),TEXT("EIGHT STEPS AROUND THE ROOM, THEN THE BELL"),
            0x8aa4ff,0xffffff,90,4.4f, 13,12,104,12,11,false,.8f, 170,720,{3,4,5,2}},
        {TEXT("OREN"),TEXT("DEPOSED KING"),TEXT("A CLEAVER-SCEPTRE"),{TEXT("SLOW, HEAVY AND THROUGH ANY GUARD. EACH"),TEXT("ELITE YOU BEAT ADDS AN ARM TO THE THRONE.")},
            TEXT("DECREE"),TEXT("STONE TEETH RISE IN A LINE AHEAD"),TEXT("WALKING THRONE"),TEXT("A STONE THRONE STRIKES ONCE FOR EVERY ARM"),
            0xa8c868,0xffe9a0,125,3.7f, 29,16,108,26,27,true,1.3f, 220,780,{5,3,1,5}},
        {TEXT("COCHI"),TEXT("THE DYER"),TEXT("LIVING DYE"),{TEXT("MALLET, COMB, HOOK: EACH HIT IS ANOTHER"),TEXT("TOOL. THE LAST ONE PULLS FOES IN.")},
            TEXT("SPILL"),TEXT("PAY 6 HEALTH FOR DYE SPIKES. EACH KILL RETURNS 8"),TEXT("VAT DAY"),TEXT("THE FLOOR FLOODS TWICE AND MENDS YOU"),
            0xe83868,0xffc0d0,95,4.1f, 16,14,96,16,15,false,1.f, 180,720,{4,3,3,3}},
        {TEXT("IKO"),TEXT("SHADOW PUPPETEER"),TEXT("A LAMP AND PAPER PUPPETS"),{TEXT("EVERY FOE YOUR SHADOWS TOUCH BRINGS THE"),TEXT("NEXT SHADOW SOONER.")},
            TEXT("HAND SHADOWS"),TEXT("HERON FLIES, BOAR KNOCKS DOWN, HARE BITES AGAIN"),TEXT("FULL HOUSE"),TEXT("ALL THREE SHADOWS, IN BOTH DIRECTIONS"),
            0xffd070,0xffffff,95,4.f, 14,12,106,15,14,false,.85f, 150,700,{3,5,3,2}},
        {TEXT("DAGNY"),TEXT("HOUSE MOVER"),TEXT("A WARDROBE ON A CHAIN"),{TEXT("EVERY THIRD HIT KNOCKS A FOE INTO"),TEXT("WHOEVER STANDS BEHIND.")},
            TEXT("DELIVERY"),TEXT("THROW THE WARDROBE AND SHUT FOES INSIDE"),TEXT("EVERYTHING MUST GO"),TEXT("FURNITURE FALLS ON THE ROOM"),
            0xffc060,0xfff0d0,120,3.8f, 23,15,112,21,21,false,1.25f, 280,760,{4,4,2,4}},
        {TEXT("ANSELM"),TEXT("THE NIGHT TRAM"),TEXT("TWO TICKET PUNCHES"),{TEXT("PUNCH THE SAME FOE FIVE TIMES AND ITS"),TEXT("TICKET EXPIRES.")},
            TEXT("TRANSFER"),TEXT("SET A STOP, THEN PRESS AGAIN TO CUT YOUR WAY BACK"),TEXT("LAST STOP"),TEXT("A GHOST TRAM RUNS THROUGH THE ROOM"),
            0x60e8b0,0xffffff,95,4.5f, 12,12,82,11,10,false,.8f, 160,720,{3,2,5,2}},
        {TEXT("HALLORAN"),TEXT("THE MOTH KNIGHT"),TEXT("A LANTERN LANCE"),{TEXT("A MOTH EATS ONE SHOT THROWN AT YOU, THEN"),TEXT("NEEDS 5 SECONDS TO RETURN.")},
            TEXT("DUST"),TEXT("A CLOUD THAT MENDS YOU AND SLOWS FOES"),TEXT("LAMP COURT"),TEXT("A RING OF MOTHS STRIKES, HEALS AND GUARDS YOU"),
            0xffe0a0,0xffffff,105,3.9f, 19,13,130,19,18,false,1.05f, 420,840,{2,5,2,4}},
        {TEXT("WREN"),TEXT("THE LAST SEXTON"),TEXT("A GRAVE SPADE WITH A BELL"),{TEXT("FALLEN FOES CAN BE CALLED BACK. A BEATEN"),TEXT("BOSS LEAVES A CANDLE: RAISES LAST TWICE AS LONG.")},
            TEXT("SECOND SHIFT"),TEXT("RAISE UP TO 5 FALLEN FOES AND 1 ELITE FOR 12 SECONDS"),TEXT("DEVIL FORM"),TEXT("20 SECONDS AS THE WALKING OSSUARY"),
            0x98f070,0xf0ffe0,95,3.9f, 19,14,102,18,17,false,1.05f, 420,1500,{3,3,2,3}},
        {TEXT("MARLOWE"),TEXT("THE NIGHT LIFT"),TEXT("TWO BRASS LEVERS"),{TEXT("EVERY THIRD HIT, YOUR LIFT CAGE SWINGS TOO"),TEXT("AND REACHES FURTHER THAN YOU DO.")},
            TEXT("BETWEEN FLOORS"),TEXT("A CAGE SHUTS ON A FOE, LIFTS IT AND DROPS IT"),TEXT("OUT OF SERVICE"),TEXT("TIME STOPS: FOES 3 SECONDS, BOSSES 2. HITS LAND AT ONCE"),
            0xffc050,0x9a5ac0,100,4.f, 18,13,100,17,16,false,1.f, 300,1080,{3,3,3,4}},
        {TEXT("PILAR"),TEXT("THE LAST CHAMPION"),TEXT("HEELS AND A FAN"),{TEXT("WHILE ENCORE STANDS APART, SHE COPIES"),TEXT("EVERY SWING YOU MAKE.")},
            TEXT("LEAD"),TEXT("LEAVE ENCORE BEHIND, THEN PRESS AGAIN TO SWAP PLACES"),TEXT("LAST DANCE"),TEXT("YOU BOTH CROSS THE ROOM, CUTTING ALL BETWEEN"),
            0xff8a3c,0xe8f0ff,100,4.5f, 13,10,88,12,11,false,.85f, 200,740,{3,3,5,1}},
        {TEXT("BRUNO"),TEXT("THE PASTRY COOK"),TEXT("A SUGAR HAMMER"),{TEXT("EVERY THIRD HIT LEAVES FOES STICKY"),TEXT("AND SLOW.")},
            TEXT("BLOW GLASS"),TEXT("A SUGAR WALL STOPS SHOTS, THEN BURSTS FORWARD"),TEXT("SHOWPIECE"),TEXT("A GIANT OF CANDY LANDS ON THE ROOM"),
            0xff7ab0,0xfff0d8,120,3.7f, 22,16,104,21,21,false,1.2f, 260,760,{4,3,1,5}},
        {TEXT("OTTILIE"),TEXT("THE FORECAST"),TEXT("AN UMBRELLA"),{TEXT("EVERY THIRD HIT SENDS A GUST THROUGH"),TEXT("EVERYONE IN FRONT.")},
            TEXT("FORECAST"),TEXT("WIND, THEN HAIL, THEN FOG: SOMETHING NEW EACH TIME"),TEXT("RED WARNING"),TEXT("ALL OF THE WEATHER AT ONCE"),
            0xffe04a,0x6ab8ff,95,4.1f, 15,12,108,16,15,false,1.f, 200,760,{3,5,3,2}},
        {TEXT("CASSIO"),TEXT("THE CARD SHOP"),TEXT("A DECK OF STEEL CARDS"),{TEXT("WINNING A SIDE BET MAKES THE NEXT ONE"),TEXT("PAY BETTER, UP TO THREE TIMES.")},
            TEXT("SIDE BET"),TEXT("PAY 10 HEALTH: LAND 5 HITS IN TIME TO WIN IT BACK"),TEXT("DOUBLE OR NOTHING"),TEXT("A COIN DECIDES: A HUGE HIT AND GOLD, OR IT COSTS YOU"),
            0xe84a5a,0xfff0c0,95,4.2f, 15,13,96,14,13,false,.95f, 300,700,{4,3,4,2}},
        {TEXT("NOOR"),TEXT("THE SIGNWRITER"),TEXT("A BRUSH OF LIGHT"),{TEXT("THE FIRST HIT AFTER PASSING YOUR ARROW"),TEXT("DEALS HALF AS MUCH AGAIN.")},
            TEXT("ARROW"),TEXT("A SIGN THAT SPEEDS YOU UP AND SHOCKS FOES"),TEXT("OPEN ALL NIGHT"),TEXT("SIGNS FILL THE ROOM AND STRIKE ONE BY ONE"),
            0x4af0ff,0xff5ad8,100,4.4f, 14,11,94,13,12,false,.85f, 240,740,{3,3,5,1}},
        {TEXT("ISKO"),TEXT("THE NIGHT ROUTE"),TEXT("A LONG CUE"),{TEXT("A BALL HITS HARDER WITH EVERY BOUNCE"),TEXT("IT HAS MADE.")},
            TEXT("BANK SHOT"),TEXT("A BALL THAT BOUNCES FROM WALL TO FOE TO FOE"),TEXT("CLEAR THE TABLE"),TEXT("NINE BALLS BREAK, SCATTER AND BURST"),
            0xff5a8a,0xffe060,95,4.1f, 15,12,118,16,15,false,.95f, 170,740,{3,5,3,2}},
        {TEXT("DODONG"),TEXT("PRIDE OF THE PIER"),TEXT("WRAPPED FISTS"),{TEXT("EVERY BLOW YOU SLIP ADDS POWER TO YOUR"),TEXT("NEXT TWELVE ROUNDS.")},
            TEXT("SLIP"),TEXT("LEAN AWAY FROM A BLOW: YOUR NEXT HIT IS CRITICAL"),TEXT("TWELVE ROUNDS"),TEXT("A STORM OF PUNCHES, THEN ONE GIANT LEFT"),
            0xff6a2a,0xfff0d0,105,4.4f, 11,12,74,10,9,false,.8f, 100,720,{4,1,5,3}},
        {TEXT("LIGAYA"),TEXT("THE KITE MAKER"),TEXT("A RACKET OF LIGHT"),{TEXT("EACH SHOT YOU RETURN MAKES THE RALLY"),TEXT("FASTER AND HARDER.")},
            TEXT("SERVE"),TEXT("SEND EVERY SHOT NEAR YOU BACK, OR SERVE YOUR OWN"),TEXT("MATCH POINT"),TEXT("ONE BALL, FIVE RETURNS, ONE SMASH"),
            0x8affc8,0xffd0f0,90,4.4f, 13,11,96,13,12,false,.85f, 130,720,{3,4,4,2}},
        {TEXT("JAY"),TEXT("SAWHAND"),TEXT("BRASS CHAINSAW"),{TEXT("HITS WARM THE ENGINE. TWO MORE FORMS"),TEXT("WAIT INSIDE, AND SPROCKET BITES.")},
            TEXT("ROAD CUT"),TEXT("DRAG THE SAW ALONG THE FLOOR THROUGH EVERYONE"),TEXT("REDLINE"),TEXT("SPROCKET LOCKS IN. USE IT AGAIN FOR OVERDRIVE"),
            0x3fc8b8,0xffb84a,105,4.1f, 22,16,104,17,16,false,1.05f, 170,900,{5,3,4,4}},
        {TEXT("JAY"),TEXT("NIGHT ORGANIST"),TEXT("TWO ORGAN-PIPE PISTOLS"),{TEXT("SHOTS FROM FAR AWAY. EVERY THIRD ONE DRAWS"),TEXT("BLOOD, AND SO DOES DASHING THROUGH A FOE.")},
            TEXT("NIGHT CHORUS"),TEXT("SPEND BLOOD: BATS BITE FOES AND CARRY HEALTH BACK"),TEXT("TOCCATA"),TEXT("10 SECONDS AT THE ORGAN: EVERY GREAT CHORD STRIKES"),
            0xf04860,0xf0c060,85,4.2f, 9,9,0,10,10,false,.55f, 240,960,{2,5,4,2}},
    };
    return Info[FMath::Clamp(Hero,0,int32(SpireHero::Count)-1)];
}
const TCHAR* SpireLookName(int32 Hero,int32 Look)
{
    static const TCHAR* Names[SpireHero::Count][7]={
        {TEXT("LANTERN KEEPER"),TEXT("RAIN WATCH"),TEXT("HARVEST MOON"),TEXT("BONFIRE MARSHAL"),TEXT("THE LAST LIGHT")},
        {TEXT("STAR NAVIGATOR"),TEXT("DOCKHAND"),TEXT("POLAR CHARTER"),TEXT("ORRERY KNIGHT"),TEXT("LIVING CONSTELLATION")},
        {TEXT("THE CONDUCTOR"),TEXT("REHEARSAL"),TEXT("MASKED BALL"),TEXT("GRAND FINALE"),TEXT("PHANTOM SYMPHONY")},
        {TEXT("FAN DUELIST"),TEXT("MARKET DAY"),TEXT("AUTUMN FOLD"),TEXT("ORIGAMI GENERAL"),TEXT("THOUSAND CRANES")},
        {TEXT("STORM COURIER"),TEXT("PAPER ROUND"),TEXT("NIGHT MAIL"),TEXT("TEMPEST PILOT"),TEXT("LIVING THUNDERHEAD")},
        {TEXT("INK PAINTER"),TEXT("STUDIO DAY"),TEXT("INDIGO DYE"),TEXT("GILDED SCROLL"),TEXT("WET INK")},
        {TEXT("THE BROKER"),TEXT("MARKET CALLER"),TEXT("NIGHT AUCTION"),TEXT("GOLDEN GAVEL"),TEXT("THE INVISIBLE HAND")},
        {TEXT("TAILOR'S APPRENTICE"),TEXT("WASH DAY"),TEXT("WINTER PATCH"),TEXT("ROYAL UPHOLSTERER"),TEXT("THE MOONLIT QUILT")},
        {TEXT("HACKER"),TEXT("NIGHT CLASS"),TEXT("RED TEAM"),TEXT("FIREWALL"),TEXT("ZERO DAY"),TEXT("THE KERNEL")},
        {TEXT("FASHIONISTA"),TEXT("THRIFT FIND"),TEXT("RUNWAY BLACK"),TEXT("STAINED GLASS"),TEXT("HARVEST MOON"),TEXT("THE LAST COLLECTION")},
        {TEXT("THIRD MOVEMENT"),TEXT("BUSKER"),TEXT("ROOFTOP SESSION"),TEXT("THE CONDUCTOR"),TEXT("NOCTURNE"),TEXT("THE LAST MOVEMENT")},
        {TEXT("ONE MORE REP"),TEXT("GARAGE GYM"),TEXT("NIGHT SHIFT"),TEXT("FORGE HEART"),TEXT("JADE COLOSSUS"),TEXT("WORLDLIFTER")},
        {TEXT("UNMASKED"),TEXT("FIRST CRACK"),TEXT("ASH WALKER"),TEXT("GILDED SCARS"),TEXT("NIGHT BLOOM"),TEXT("UNBROKEN")},
        {TEXT("UNANSWERED"),TEXT("RAINY DAY"),TEXT("BLACK ICE"),TEXT("WINTER ROSE"),TEXT("NORTHERN LIGHTS"),TEXT("FIRST SPRING")},
        {TEXT("WIND-UP STRAY"),TEXT("SCRAPYARD"),TEXT("BLUE STEEL"),TEXT("GOLDEN MOVEMENT"),TEXT("RUST WOLF"),TEXT("THE GRAND CLOCK")},
        {TEXT("FIREWORK MAKER"),TEXT("NIGHT MARKET"),TEXT("COLD SPARKS"),TEXT("GOLDEN RAIN"),TEXT("PHANTOM PARADE"),TEXT("NEW YEAR")},
        {TEXT("BELLFLOWER DUELIST"),TEXT("PRACTICE WHITES"),TEXT("MASKED BALL"),TEXT("GLASS GARDEN"),TEXT("MIDNIGHT BELL"),TEXT("THE LAST DANCE")},
        {TEXT("DEPOSED KING"),TEXT("BEGGAR KING"),TEXT("TIDE KING"),TEXT("HARVEST KING"),TEXT("KING OF BONES"),TEXT("THE FIRST KING")},
        {TEXT("THE DYER"),TEXT("BLUEBERRY"),TEXT("INK THIEF"),TEXT("SAFFRON"),TEXT("POISON GARDEN"),TEXT("THE FIRST DYE")},
        {TEXT("SHADOW PUPPETEER"),TEXT("STREET SHOW"),TEXT("BLUE LANTERN"),TEXT("RED THEATER"),TEXT("FOX LANTERN"),TEXT("THE FIRST LIGHT")},
        {TEXT("HOUSE MOVER"),TEXT("SUNDAY MOVERS"),TEXT("ICE BOX"),TEXT("GRAND ANTIQUE"),TEXT("HAUNTED HOUSE"),TEXT("PALACE MOVER")},
        {TEXT("THE NIGHT TRAM"),TEXT("DAY SHIFT"),TEXT("RED LINE"),TEXT("GOLDEN EXPRESS"),TEXT("GHOST TRAIN"),TEXT("THE MILKY WAY LINE")},
        {TEXT("THE MOTH KNIGHT"),TEXT("DUSTY CLOAK"),TEXT("BLUE MORPHO"),TEXT("EMPEROR MOTH"),TEXT("MOONLESS MOTH"),TEXT("LANTERN OF DAWN")},
        {TEXT("THE LAST SEXTON"),TEXT("MUDLARK"),TEXT("WINTER BURIAL"),TEXT("GILDED CRYPT"),TEXT("BLOOD MOON"),TEXT("THE LAST LIGHT")},
        {TEXT("THE NIGHT LIFT"),TEXT("SERVICE DOOR"),TEXT("GRAND HOTEL"),TEXT("PENTHOUSE"),TEXT("BASEMENT THIRTEEN"),TEXT("TOP FLOOR")},
        {TEXT("THE LAST CHAMPION"),TEXT("REHEARSAL"),TEXT("BLUE TANGO"),TEXT("GOLD TROPHY"),TEXT("BLACK SWAN"),TEXT("THE LAST WALTZ")},
        {TEXT("THE PASTRY COOK"),TEXT("DAY-OLD BREAD"),TEXT("MINT ICE"),TEXT("WEDDING CAKE"),TEXT("BURNT SUGAR"),TEXT("THE FIRST SWEET")},
        {TEXT("THE FORECAST"),TEXT("DRIZZLE"),TEXT("BLUE SKY"),TEXT("GOLDEN HOUR"),TEXT("BLACK STORM"),TEXT("NORTHERN LIGHTS")},
        {TEXT("THE CARD SHOP"),TEXT("BUS STATION TRICK"),TEXT("BLUE DECK"),TEXT("HOUSE MONEY"),TEXT("LAST HAND"),TEXT("ROYAL FLUSH")},
        {TEXT("THE SIGNWRITER"),TEXT("PRIMER GRAY"),TEXT("BLUEPRINT"),TEXT("SUNSET STRIP"),TEXT("DEAD CHANNEL"),TEXT("CITY OF LIGHTS")},
        {TEXT("JEEPNEY PAINTER"),TEXT("STREET CORNER HUSTLE"),TEXT("NIGHT ROUTE"),TEXT("FIESTA KING"),TEXT("GHOST JEEPNEY"),TEXT("GALAXY BREAK")},
        {TEXT("PRIDE OF THE PIER"),TEXT("EARLY SHIFT"),TEXT("TYPHOON SEASON"),TEXT("CHAMPION OF THE PIER"),TEXT("DEEP SEA FIST"),TEXT("THE UNBEATEN")},
        {TEXT("THE KITE MAKER"),TEXT("BACKYARD RALLY"),TEXT("SEA BREEZE"),TEXT("FESTIVAL OF KITES"),TEXT("STORM KITE"),TEXT("FIRST MORNING")},
        {TEXT("OVERTIME"),TEXT("NIGHT SHIFT"),TEXT("DEEP WATER"),TEXT("GOLDEN BULL"),TEXT("ACID MANTIS"),TEXT("STARWYRM"),TEXT("ENRAGED")},
        {TEXT("TOCCATA"),TEXT("NIGHT PORTER"),TEXT("MASQUERADE"),TEXT("BLOOD BARON"),TEXT("MIDNIGHT SWARM"),TEXT("ETERNAL ECLIPSE")}};
    return Names[FMath::Clamp(Hero,0,int32(SpireHero::Count)-1)][FMath::Clamp(Look,0,SpireLooks(Hero))];
}
const FSpireTier& SpireTierInfo(int32 Tier)
{
    static const FSpireTier Info[SpireTierCount+1]={{TEXT("COMMON"),300,0xb8c8d0},{TEXT("RARE"),900,0x4aa8ff},{TEXT("LEGENDARY"),2500,0xffb030},{TEXT("MYTHICAL"),6000,0xff5ad0},{TEXT("TITAN"),15000,0xffe27a},{TEXT("ENRAGED"),40000,0xff2a4a}};
    return Info[FMath::Clamp(Tier,0,SpireTierCount)];
}

int32 ASpireController::Nearest(float FromX,float FromY,float Range,int32 Skip,bool bFoesOnly) const
{
    int32 Best=-1;
    for(int32 I=0;I<Enemies.Num();I++)
    {
        const FSpireEnemy& E=Enemies[I];
        const float D=FMath::Abs(E.X-FromX)+FMath::Abs(E.Y-FromY)*1.4f;
        if(I==Skip||E.HP<=0||(bFoesOnly&&E.Charm)||D>=Range) continue;
        Range=D; Best=I;
    }
    return Best;
}
void ASpireController::RaiseGhost(FVector2f At)
{
    if(Allies.Num()>=4) Allies.RemoveAt(0);
    Allies.Add(FSpireAlly{At,540});
    Sfx(ESpireSound::Ghost,At.X);
    Fx.Ring(At+FVector2f(0,-28),10,110,14,SpireRgb(0xff9238));
    Fx.Sparks(At+FVector2f(0,-20),0,16,.8f,SpireRgb(0xffc060));
}
void ASpireController::Paint(float Dir,float Lead)
{
    FSpireShot S{{X+Lead*Dir,Y-22},{8.5*Dir,0},true,30,80};
    S.Kind=ESpireShot::Beast;
    Shots.Add(S);
}
void ASpireController::Skill()
{
    const FSpireHeroInfo& Me=SpireHeroInfo(Hero());
    const FLinearColor Tint=SpireRgb(Me.Tone);
    if(WearShadow()) return;
    if(Bolt||Roll||Dash) return;
    const FVector2f Chest(X,Y-28);
    switch(Hero())
    {
    case SpireHero::Ren:
    {
        // The hook goes to the closest foe ahead.
        int32 Best=-1; float Near=380;
        for(int32 I=0;I<Enemies.Num();I++)
        {
            const float DX=(Enemies[I].X-X)*Face;
            if(Enemies[I].HP>0&&DX>0&&DX<Near&&FMath::Abs(Enemies[I].Y-Y)<80) { Near=DX; Best=I; }
        }
        const float Length=Best>=0?Near:300;
        Fx.Beam(Chest,Chest+FVector2f(Length*Face,-2),4,12,Tint);
        if(Best>=0)
        {
            FSpireEnemy& E=Enemies[Best];
            Hit(E,16,true,.9f);
            E.Wind=0; E.Stun=FMath::Max(E.Stun,E.Kind==3?14:46);
            if(E.Kind!=3) { E.Pull=X+48*Face; }
        }
        break;
    }
    case SpireHero::Ione:
        WellAt=FVector2f(X+130*Face,Y-30); Well=66;
        Fx.Ring(WellAt,260,30,26,Tint); Fx.Flash(WellAt,260,20,SpireRgb(0x4070e0));
        break;
    case SpireHero::Verrine:
    {
        const int32 I=Nearest(X,Y,420,-1,true);
        if(I<0) { Label(X,Y-74,TEXT("NO ONE NEAR"),0xb0c0c0); return; }
        FSpireEnemy& E=Enemies[I];
        const FVector2f At(E.X,E.Y-36);
        Fx.Beam(Chest,At,5,16,SpireRgb(0xffd870)); Fx.Ring(At,80,16,16,SpireRgb(0xffd870));
        E.Wind=0; E.bSeen=true;
        if(E.Kind==3) { E.Stun=FMath::Max(E.Stun,80); Hit(E,20,true); }
        else { E.Charm=480; E.Stun=0; E.Cool=10; Label(E.X,E.Y-92,TEXT("BOUND"),0xffd870,2.2f); }
        break;
    }
    case SpireHero::Tessho:
    {
        FSpireShot S{{X+20*Face,Y-30},{11.0*Face,0},true,26,44};
        S.Kind=ESpireShot::Gust;
        Shots.Add(S);
        break;
    }
    case SpireHero::Juno:
        Dash=8; DashFrom=X; V=0; Swing=0; bDive=false; Safe=FMath::Max(Safe,16);
        for(FSpireEnemy& E:Enemies) E.bCut=false;
        Fx.Flash(Chest,190,9,Tint); Fx.Sparks(Chest,-Face,16,1,SpireRgb(0xb4f2ff));
        break;
    case SpireHero::Tamsin:
        // The shot itself comes when the count runs out.
        Aim=AimLength; Swing=0;
        Fx.Ring(Chest+FVector2f(24*Face,0),70,8,AimLength,Tint);
        break;
    case SpireHero::Bastian:
        if(Patch>3) PatchMove();
        else if(Patch==1)
        {
            // The Warden's slam, both ways at once.
            const FVector2f At(X+40*Face,Y-4);
            Fx.Dust(At,0,22,2); Fx.Ring(At,20,300,18,SpireRgb(0xff9a5a,.9f)); Fx.Flash(At,260,10,SpireRgb(0xff8a4a));
            Shake=FMath::Max(Shake,10.f); ShakeAt=FVector2f(0,10);
            Sfx(ESpireSound::BossSlam,X);
            for(FSpireEnemy& E:Enemies) if(FMath::Abs(E.X-At.X)<200&&Gap(E,Y)<90) { Hit(E,44,true,1.5f); E.Wind=0; E.Stun=FMath::Max(E.Stun,E.Kind==3?16:60); }
        }
        else if(Patch==2)
        {
            // Mother's embers.
            for(int32 I=0;I<5;I++) Shots.Add(FSpireShot{{X+18*Face,Y-34},{(9.4-FMath::Abs(I-2)*.7)*Face,(I-2)*1.5},true,20,70});
            Fx.Flash(Chest,220,10,SpireRgb(0xff9a5a));
        }
        else if(Patch==3)
        {
            // Case Closed, for whoever is nearest.
            const int32 I=Nearest(X,Y,460,-1,true);
            const float Under=I<0?X+170*Face:Enemies[I].X;
            Seals.Add({FVector2f(Under,FloorUnder(Under,(I<0?Y:Enemies[I].Y)-4)),SealFall-26,true});
        }
        else
        {
            const FVector2f To=Chest+FVector2f(300*Face,0);
            Fx.Beam(Chest,To,6,18,SpireRgb(0xc8f2ff)); Fx.Beam(Chest,To,2,26,SpireRgb(Me.Edge));
            for(FSpireEnemy& E:Enemies) if((E.X-X)*Face>-10&&(E.X-X)*Face<310&&Gap(E,Y)<70) { Hit(E,34,true,1.1f); E.Wind=0; E.Stun=FMath::Max(E.Stun,E.Kind==3?14:70); }
        }
        break;
    case SpireHero::Jay:
        if(!RunExploit()) return;
        break;
    case SpireHero::Organist: if(!Chorus()) return; break;
    case SpireHero::Fashion:
        PocketShot();
        return;
    case SpireHero::Movement: case SpireHero::Lifter: case SpireHero::Unmasked: case SpireHero::Unanswered:
        if(!FourSkill()) return;
        break;
    case SpireHero::Gil: case SpireHero::Saffi: case SpireHero::Delphine: case SpireHero::Oren: case SpireHero::Cochi:
    case SpireHero::Iko: case SpireHero::Dagny: case SpireHero::Anselm: case SpireHero::Halloran: case SpireHero::Wren:
        if(!NineSkill()) return;
        break;
    case SpireHero::Marlowe: case SpireHero::Pilar: case SpireHero::Bruno: case SpireHero::Ottilie: case SpireHero::Cassio:
    case SpireHero::Noor: case SpireHero::Isko: case SpireHero::Dodong: case SpireHero::Ligaya:
        if(!GuestSkill()) return;
        break;
    case SpireHero::Saw:
        if(!SawSkill()) return;
        break;
    default:
        Paint(Face,20);
        Fx.Smoke(Chest,Face,8,SpireRgb(0x2a2350,.9f));
        break;
    }
    Sfx(ESpireSound(int32(ESpireSound::SkillRen)+Hero()),X);
    Bolt=PerkWait(Hero()==SpireHero::Saw?SpireSawForm(SawForm).SkillWait:Me.SkillWait,false); Casting=22;
    if(Boons[SpireBoon::Overclock]) Bolt=Bolt*3/4;
    BoonSkill();
}
void ASpireController::Ultimate()
{
    const FSpireHeroInfo& Me=SpireHeroInfo(Hero());
    if(Nova||Dash||!bGround||Focus||Devil||Spin||Stopped||Melt||SawCut) return;
    if(Hero()==SpireHero::Saw) { SawUltimate(); return; }
    if(Hero()==SpireHero::Fashion)
    {
        // Two slow seconds to line it up; the shot itself is the usual moment.
        Nova=PerkWait(Me.UltimateWait,true); Focus=FocusLength; Lull=FMath::Max(Lull,FocusLength); Swing=Guard=0;
        Sfx(ESpireSound::Cast,X,.8f,.6f); Fx.Ring({X,Y-30},260,30,24,SpireRgb(Me.Edge));
        return;
    }
    if(Hero()==SpireHero::Tamsin)
    {
        // With nobody marked, the closest three are up for sale.
        if(!Enemies.ContainsByPredicate([](const FSpireEnemy& E){return E.HP>0&&E.bBid;}))
            for(int32 K=0;K<3;K++) { int32 Best=-1; float Near=520; for(int32 I=0;I<Enemies.Num();I++) { const float D=FMath::Abs(Enemies[I].X-X)+FMath::Abs(Enemies[I].Y-Y); if(Enemies[I].HP>0&&!Enemies[I].bBid&&D<Near) { Near=D; Best=I; } } if(Best>=0) Enemies[Best].bBid=true; }
        for(FSpireEnemy& E:Enemies) if(E.bBid) { E.Wind=0; E.Stun=FMath::Max(E.Stun,UltLength+30); }
    }
    // The world holds its breath; Unleash follows on the beat.
    Nova=PerkWait(Me.UltimateWait,true); Ulting=UltLength; Swing=Roll=Guard=Strike=JumpBuffer=0; Vx=Push=0;
    Sfx(ESpireSound::Cast,X,.8f,.75f);
}
void ASpireController::Unleash()
{
    const FSpireHeroInfo& Me=SpireHeroInfo(Hero());
    const FVector2f Chest(X,Y-26);
    Sfx(ESpireSound(int32(ESpireSound::UltRen)+Hero()),X);
    Fx.Ring(Chest,30,370,20,SpireRgb(Me.Tone)); Fx.Ring(Chest,10,290,26,SpireRgb(Me.Edge,.7f));
    Fx.Flash(Chest,420,14,SpireRgb(Me.Tone,.8f)); Fx.Sparks(Chest,0,34,1.2f,SpireRgb(Me.Edge));
    Shake=FMath::Max(Shake,8.f); Punch=.05f;
    auto Close=[this](const FSpireEnemy& E,float R){ return E.HP>0&&FVector2D::Distance({X,Y},{E.X,E.Y})<R; };
    switch(Hero())
    {
    case SpireHero::Ren:
        for(int32 I=-1;I<=1;I++) RaiseGhost(FVector2f(X+I*46,Y));
        break;
    case SpireHero::Ione:
        for(FSpireEnemy& E:Enemies) if(Close(E,250)) { Hit(E,52,true,1.6f); E.Push*=2.2f; }
        break;
    case SpireHero::Verrine:
        for(FSpireEnemy& E:Enemies) if(Close(E,330)) { Hit(E,30,true,1); E.Wind=0; E.Stun=FMath::Max(E.Stun,E.Kind==3?70:150); }
        break;
    case SpireHero::Tessho:
        for(FSpireEnemy& E:Enemies)
            if(Close(E,560)&&Gap(E,Y)<330)
            {
                E.Mark+=54; E.MarkTime=34;
                Fx.Beam({E.X-46,E.Y-62},{E.X+46,E.Y-10},3,30,SpireRgb(Me.Edge)); Fx.Beam({E.X+46,E.Y-62},{E.X-46,E.Y-10},3,30,SpireRgb(Me.Tone));
            }
        break;
    case SpireHero::Juno:
        Storm=84;
        break;
    case SpireHero::Tamsin:
        for(FSpireEnemy& E:Enemies)
            if(E.bBid&&E.HP>0)
            {
                const FVector2f At(E.X,E.Y-(E.Kind==3?60:32));
                for(int32 S=-1;S<=1;S+=2) Fx.Beam(At+FVector2f(S*120.f,0),At+FVector2f(S*14.f,0),26,14,SpireRgb(0xffd860));
                Fx.Ring(At,20,170,16,SpireRgb(Me.Edge)); Fx.Flash(At,200,10,SpireRgb(Me.Tone));
                E.bBid=false; Hit(E,72,true,1.7f);
            }
        break;
    case SpireHero::Bastian:
        TuckIn(258);
        break;
    case SpireHero::Jay:
        Root=RootLength;
        break;
    case SpireHero::Organist: Perform(); break;
    case SpireHero::Fashion:
        FinalCut();
        break;
    case SpireHero::Movement: case SpireHero::Lifter: case SpireHero::Unmasked: case SpireHero::Unanswered:
        FourUltimate(false);
        break;
    case SpireHero::Gil: case SpireHero::Saffi: case SpireHero::Delphine: case SpireHero::Oren: case SpireHero::Cochi:
    case SpireHero::Iko: case SpireHero::Dagny: case SpireHero::Anselm: case SpireHero::Halloran: case SpireHero::Wren:
    case SpireHero::Marlowe: case SpireHero::Pilar: case SpireHero::Bruno: case SpireHero::Ottilie: case SpireHero::Cassio:
    case SpireHero::Noor: case SpireHero::Isko: case SpireHero::Dodong: case SpireHero::Ligaya: case SpireHero::Saw:
        break;
    default:
        for(int32 I=0;I<3;I++) { Paint(1,10-I*50.f); Paint(-1,10-I*50.f); }
        break;
    }
}
void ASpireController::TuckIn(float Ahead)
{
    // One of the quilt's hands comes down.
    const FVector2f At(X+Ahead*Face,Y-4);
    Fx.Dust(At,0,26,2.2f); Fx.Ring(At,20,260,18,SpireRgb(0x9ae4ff,.9f)); Fx.Flash(At,260,10,SpireRgb(0x8fd4ec));
    Shake=FMath::Max(Shake,12.f); ShakeAt=FVector2f(0,12);
    Sfx(ESpireSound::BossSlam,At.X,.9f,1.1f);
    for(FSpireEnemy& E:Enemies)
    {
        const float D=(E.X-X)*Face;
        if(D>-120&&D<430&&Gap(E,Y)<130) { Hit(E,46,true,1.6f); E.Wind=0; E.Stun=FMath::Max(E.Stun,E.Kind==3?60:120); }
    }
}
void ASpireController::Bang()
{
    const FVector2f Hand(X+26*Face,Y-34);
    int32 Best=-1; float Near=680;
    for(int32 I=0;I<Enemies.Num();I++)
    {
        const float D=(Enemies[I].X-X)*Face;
        if(Enemies[I].HP>0&&D>-10&&D<Near&&FMath::Abs(Enemies[I].Y-Y)<(Enemies[I].Kind==3?110:62)) { Near=D; Best=I; }
    }
    const FVector2f To(Best>=0?Enemies[Best].X:Hand.X+640*Face,Best>=0?Enemies[Best].Y-(Enemies[Best].Kind==3?60:32):Hand.Y);
    Fx.Beam(Hand,To,12,12,SpireRgb(0xffffff)); Fx.Beam(Hand,To,26,9,SpireRgb(0xffcf4a,.6f));
    Fx.Flash(Hand,190,8,SpireRgb(0xffe08a)); Fx.Ring(To,14,170,13,SpireRgb(0x9ff4ee));
    Push-=Face*5; Shake=FMath::Max(Shake,9.f); ShakeAt=FVector2f(-9*Face,0);
    Sfx(ESpireSound::Crunch,To.X,1.1f,.7f);
    if(Best>=0) { Hit(Enemies[Best],58,true,1.8f); Enemies[Best].Wind=0; Enemies[Best].Stun=FMath::Max(Enemies[Best].Stun,Enemies[Best].Kind==3?20:50); }
}
bool ASpireController::Settle()
{
    // A marked foe pays in Tamsin's place, and she is a little less each time.
    if(Hero()!=SpireHero::Tamsin) return false;
    int32 Payer=-1;
    for(int32 I=0;I<Enemies.Num();I++) if(Enemies[I].HP>0&&Enemies[I].bBid&&(Payer<0||Enemies[I].Kind!=3)) Payer=I;
    if(Payer<0||MaxHealth()<=50) return false;
    FSpireEnemy& E=Enemies[Payer];
    Toll+=20; HP=FMath::Min(30,MaxHealth()); Drain=float(HP)/MaxHealth();
    E.bBid=false; Safe=100; Freeze=14; Punch=.06f;
    Fx.Beam({X,Y-30},{E.X,E.Y-32},8,26,SpireRgb(0xffcf4a));
    Fx.Ring({X,Y-28},20,300,22,SpireRgb(0xffcf4a)); Fx.Flash({X,Y-28},320,14,SpireRgb(0x9ff4ee));
    Label(X,Y-92,TEXT("DEBT PAID"),0xffcf4a,2.8f);
    bEcho=true; Hit(E,E.Kind==3?80:999,true,1.5f); bEcho=false;
    Sfx(ESpireSound::Buy,X,1.2f,.6f);
    return true;
}
const TCHAR* ASpireController::SkillName() const
{
    if(Shade) { const TCHAR* Worn[]={TEXT(""),TEXT("SHADOW POUNCE"),TEXT("SHADOW SPIN"),TEXT("SHADOW OF A GIANT"),TEXT("YOUR OWN SHADOW")}; return Worn[Shade]; }
    if(Hero()==SpireHero::Saw) return SpireSawForm(SawForm).Skill;
    return Devil?(Hero()==SpireHero::Gil?TEXT("POUNCE"):Hero()==SpireHero::Saffi?TEXT("PARADE"):TEXT("HEAVY SOIL")):Hero()!=SpireHero::Bastian||!Patch?SpireHeroInfo(Hero()).Skill:Patch==1?TEXT("WARDEN'S SLAM"):Patch==2?TEXT("MOTHER'S EMBERS"):Patch==3?TEXT("CASE CLOSED"):Patch==4?TEXT("LATE BLOW"):Patch==5?TEXT("ENCORE"):Patch==6?TEXT("WINDFALL"):TEXT("PRESSED FLAT");
}
void ASpireController::Landed(FSpireEnemy& E,int32 Damage)
{
    // Runs once for each of the player's own hits, never for the echoes it causes.
    if(bEcho) return;
    if(Hero()==SpireHero::Tamsin&&E.HP>0&&!E.bBid)
    {
        int32 Held=0;
        for(const FSpireEnemy& O:Enemies) Held+=O.HP>0&&O.bBid;
        if(Held<3) { E.bBid=true; Label(E.X,E.Y-96,TEXT("MARKED"),0xffcf4a,1.7f); Sfx(ESpireSound::Pickup,E.X,.8f,1.3f); }
    }
    if(Hero()==SpireHero::Fashion&&!bGunshot)
    {
        // Front hand, back hand, then both for the third cut. Landing one also feeds the pistol.
        if(Combo!=1) E.Front=MarkLength;
        if(Combo!=0) E.Back=MarkLength;
        Rounds=FMath::Min(Rounds+1,int32(RoundsFull));
    }
    OrganLanded(E); FourLanded(E,Damage); NineLanded(E,Damage); GuestLanded(E,Damage);
    if(Hero()==SpireHero::Tessho) { E.Mark+=FMath::Max(1,Damage/2); if(!E.MarkTime) E.MarkTime=26; }
    if(Hero()==SpireHero::Juno&&++Charge>=7)
    {
        Charge=0; bEcho=true;
        TArray<int32> Done;
        FVector2f From(E.X,E.Y-34);
        for(int32 Jump=0;Jump<4;Jump++)
        {
            int32 Best=-1; float Near=300;
            for(int32 I=0;I<Enemies.Num();I++)
            {
                const float D=FMath::Abs(Enemies[I].X-From.X)+FMath::Abs(Enemies[I].Y-34-From.Y);
                if(Enemies[I].HP>0&&!Done.Contains(I)&&D<Near) { Near=D; Best=I; }
            }
            if(Best<0) break;
            Done.Add(Best);
            const FVector2f To(Enemies[Best].X,Enemies[Best].Y-34);
            Bolted(Jump?From:To+FVector2f(-20,-190),To);
            Hit(Enemies[Best],26,true,1);
            From=To;
        }
        bEcho=false;
        Sfx(ESpireSound::Zap,E.X);
    }
}
void ASpireController::Bolted(FVector2f From,FVector2f To)
{
    // A jagged line in five pieces.
    FVector2f Last=From;
    for(int32 I=1;I<=5;I++)
    {
        const FVector2f Next=I==5?To:From+(To-From)*(I/5.f)+FVector2f(FMath::FRandRange(-14.f,14.f),FMath::FRandRange(-14.f,14.f));
        Fx.Beam(Last,Next,4,9,SpireRgb(0x7adcff));
        Last=Next;
    }
    Fx.Flash(To,150,8,SpireRgb(0x5cd0ff));
}
void ASpireController::StepPowers()
{
    if(Quilt&&!--Quilt&&Hero()==SpireHero::Bastian) { Fx.Ring({X-14*Face,Y-34},10,90,14,SpireRgb(0x8fd4ec)); Sfx(ESpireSound::Alert,X,.4f,1.5f); }
    if(Aim)
    {
        --Aim;
        const FVector2f Hand(X+26*Face,Y-34);
        if(Aim%3==0) Fx.Beam(Hand,Hand+FVector2f(620*Face,0),1.5f,4,SpireRgb(0xffcf4a,.7f));
        if(!Aim) Bang();
    }
    bEcho=true;
    for(FSpireEnemy& E:Enemies)
    {
        if(E.Charm&&!--E.Charm) E.Cool=40;
        if(E.MarkTime&&!--E.MarkTime&&E.HP>0)
        {
            const float Tall=E.Kind==3?60.f:32.f;
            Fx.Beam({E.X-50,E.Y-Tall-22},{E.X+50,E.Y-Tall+20},5,11,SpireRgb(0xb8ff9a));
            Sfx(ESpireSound::Reopen,E.X);
            const int32 Due=E.Mark;
            E.Mark=0;
            Hit(E,Due,true,.8f);
        }
    }
    if(Well)
    {
        --Well;
        for(FSpireEnemy& E:Enemies)
        {
            const float DX=WellAt.X-E.X;
            if(E.HP<=0||FMath::Abs(DX)>270||FMath::Abs(E.Y-30-WellAt.Y)>150) continue;
            if(E.Kind!=3) { E.X=FMath::Clamp(E.X+FMath::Clamp(DX*.09f,-7.f,7.f),E.Left,E.Right); E.Wind=0; E.Stun=FMath::Max(E.Stun,8); }
            if(Well%16==0) Hit(E,6,true,.35f);
        }
        if(Well%5==0) Fx.Ring(WellAt,150,14,14,SpireRgb(Well%2?0xf4cc6c:0x5080ff,.7f));
        if(!Well) Fx.Flash(WellAt,240,10,SpireRgb(0xffe0a0));
    }
    if(Storm)
    {
        --Storm;
        if(Storm%12==0)
        {
            TArray<int32> Near;
            for(int32 I=0;I<Enemies.Num();I++) if(Enemies[I].HP>0&&FMath::Abs(Enemies[I].X-X)<470&&FMath::Abs(Enemies[I].Y-Y)<300) Near.Add(I);
            const int32 Target=Near.Num()?Near[FMath::RandHelper(Near.Num())]:-1;
            const FVector2f To=Target>=0?FVector2f(Enemies[Target].X,Enemies[Target].Y-30):FVector2f(X+FMath::FRandRange(-300.f,300.f),Y-4);
            Bolted(To+FVector2f(30,-330),To);
            Shake=FMath::Max(Shake,5.f);
            Sfx(ESpireSound::Zap,To.X,.9f);
            if(Target>=0) Hit(Enemies[Target],28,true,1);
        }
    }
    // A ghost's kill can raise another ghost, so the list is set aside while they act.
    TArray<FSpireAlly> Pack=Allies; Allies.Reset();
    for(FSpireAlly& G:Pack)
    {
        --G.Life;
        if(G.Rising) { --G.Rising; G.Old=G.Pos; continue; }
        if(G.Cool) --G.Cool;
        if(G.Swing) --G.Swing;
        G.Old=G.Pos;
        const int32 I=Nearest(G.Pos.X,G.Pos.Y,430,-1,true);
        // Those with nobody to fight line up behind, not on top of one another.
        const int32 Place=int32(&G-&Pack[0]);
        FVector2f Goal(X-(40+(G.bRaised?Place*24:0))*Face,G.bRaised?Y:Y-6);
        if(I>=0) Goal=FVector2f(Enemies[I].X-34*(Enemies[I].X>G.Pos.X?1:-1),Enemies[I].Y);
        const FVector2f D=Goal-G.Pos;
        G.Pos+=D.GetSafeNormal()*FMath::Min(5.f,D.Size()*.16f);
        if(I<0) { if(FMath::Abs(D.X)>20) G.Face=D.X>0?1:-1; continue; }
        FSpireEnemy& E=Enemies[I];
        G.Face=E.X>=G.Pos.X?1:-1;
        if(!G.Cool&&FMath::Abs(E.X-G.Pos.X)<58&&FMath::Abs(E.Y-G.Pos.Y)<60) { G.Cool=G.bElite?64:50; G.Swing=18; Hit(E,G.bElite?18:G.bRaised?7:9,true,G.bElite?1.f:.5f); }
    }
    Pack.Append(Allies);
    while(Pack.Num()>(Hero()==SpireHero::Wren?6:4)) Pack.RemoveAt(0);
    Allies=Pack;
    for(const FSpireAlly& G:Allies) if(G.Life==1) Fx.Dust(G.Pos,0,8,1);
    Allies.RemoveAll([](const FSpireAlly& G){return G.Life<=0;});
    bEcho=false;
}
