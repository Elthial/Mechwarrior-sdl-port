#include "mechwarrior/campaign_economy.h"
#include "mechwarrior/campaign_pilots.h"
#include <assert.h>
#include <string.h>

/* 1090:67B6. The map, event substitutions and contract destinations share
 * one directory. Each prefix is followed by two separate ASCIIZ strings.
 * Population is a little-endian word even at an odd address. */
typedef struct
{
    uint8_t house, landscapeAndMarket, maximumMissionType, facility;
    uint8_t x, y, travelTimeWeight;
    uint16_t populationMillions;
    const char *name, *description;
} PlanetDefinition;

static const PlanetDefinition planets[] = {
    /* KURITA */
    { 0, 2, 0, 1, 133, 78, 8, 5203, "LUTHIEN", "CAPITAL OF THE DRACONIS COMBINE" },
    { 0, 5, 0, 1, 141, 68, 10, 4890, "PESHT", "HEAVY MILITARY GARRISON" },
    { 0, 10, 3, 0, 162, 59, 8, 2304, "QANDAHAR", "HIGHLY TOXIC ENVIRONMENT" },
    { 0, 4, 2, 1, 172, 76, 12, 950, "NEW SAMARKAND", "HOME OF THE INTERNAL SECURITY FORCE" },
    { 0, 11, 4, 0, 179, 79, 10, 2000, "TABAYAMA", "CAPITAL OF GALEDON'S PERIPHERY PREFECTURE" },
    { 0, 5, 4, 1, 166, 87, 3, 1595, "GALEDON V", "KNOWN FOR ITS HIGH GRADE INDUSTRIAL DIAMONDS" },
    { 0, 7, 4, 0, 166, 94, 12, 1009, "KAZNEJOV", "HOME OF THE 17TH GALEDON REGULARS" },
    { 0, 12, 4, 0, 159, 105, 10, 125, "THESTRIA", "FROZEN BALL KNOWN ONLY FOR PRECIOUS METAL DEPOSITS" },
    { 0, 9, 4, 0, 150, 105, 12, 100, "MISERY", "NOTABLE ONLY FOR MINING OPERATIONS" },
    { 0, 5, 4, 1, 154, 96, 12, 1009, "MATSUIDA", "NICKNAMED `NAUSEA' - PLANET IS KNOWN FOR SEAFOOD" },
    { 0, 4, 3, 1, 145, 90, 7, 4207, "OSHIKA", "HOME OF THE 16TH GALEDON REGULARS" },
    { 0, 2, 4, 1, 134, 102, 7, 5090, "IRURZUN", "A VALUABLE WORLD HOUSING A SIZABLE MILITARY FORCE" },
    { 0, 4, 4, 1, 131, 112, 4, 1872, "PROSERPINA", "HOME OF THE 9TH BENJAMIN REGULARS" },
    { 0, 2, 3, 1, 125, 96, 3, 4655, "BENJAMIN", "SUPPORTS MUCH HEAVY INDUSTRY" },
    { 0, 1, 4, 1, 108, 111, 3, 5284, "DIERON", "CAPITAL OF THE DIERON MILITARY DISTRICT" },
    { 0, 4, 4, 0, 102, 103, 7, 2310, "KESSEL", "STRONG REBEL FORCES - VISITS MAY BE DANGEROUS" },
    { 0, 5, 4, 1, 105, 91, 21, 2641, "BUCKMINSTER", "2ND SWORD OF LIGHT STATIONED HERE" },
    { 0, 11, 4, 0, 94, 88, 10, 1841, "KARBALA", "TROPICAL PARADISE - KNOWN FOR ITS PRECIOUS GEMS" },
    { 0, 6, 3, 0, 107, 83, 8, 2932, "RUBIGEN", "AN ICEY WORLD KNOWN FOR ITS WOLVERINE PELTS" },
    { 0, 11, 4, 0, 98, 77, 12, 2945, "GALUZZO", "EXOTIC WINES AND THE BEST PIZZA IN KNOWN SPACE" },
    { 0, 2, 3, 1, 113, 72, 9, 2759, "ALSHAIN", "SUPPORTS A THRIVING BATTLEMECH FACTORY" },
    { 0, 8, 3, 0, 108, 67, 6, 841, "RADSTADT", "ONE OF THE LARGEST PRISONS IN THE COMBINE IS HERE" },
    { 0, 11, 4, 1, 94, 56, 10, 784, "KIRCHBACH", "FEW RESOURCES BUT A TEMPERATE CLIMATE" },
    { 0, 2, 4, 1, 109, 55, 27, 2284, "RASALHAGUE", "LARGE INDUSTRIES AND PLENTIFUL RESOURCES" },
    { 0, 10, 2, 0, 128, 58, 3, 856, "ALBIERO", "MAIN HEADQUARTERS FOR MATABUSHI INC." },
    { 0, 7, 4, 1, 105, 101, 27, 2284, "VEGA", "HOME OF COSBY MYOMER RESEARCH COMPANY" },
    { 0, 12, 4, 0, 93, 64, 18, 765, "SKOKIE", "ICE WORLD RICH IN MINERALS" },
    { 0, 2, 0, 1, 123, 81, 10, 1010, "XINYANG", "RESORT ATMOSHPERE CATERING TO SOLDIERS ON LEAVE" },
    { 0, 10, 4, 0, 171, 98, 12, 879, "DELACRUZ", "WAR TORN - SOME LARGE INDUSTRY" },
    { 0, 12, 1, 0, 176, 64, 18, 123, "LAND'S END", "DESOLATE ROCK ON THE PERIPHERY" },
    /* STEINER */
    { 1, 3, 0, 1, 53, 96, 8, 4529, "THARKAD", "CAPITAL OF THE LYRAN COMMONWEALTH" },
    { 1, 5, 1, 1, 61, 93, 10, 3651, "DONEGAL", "RICH IN DIAMONDS, RARE METALS, AND TRADERS" },
    { 1, 5, 2, 0, 33, 99, 8, 2434, "ALARION", "HEAVY INDUSTRY AND ORBITING SHIPYARDS" },
    { 1, 2, 2, 1, 41, 86, 10, 1549, "COVENTRY", "HOME OF 2ND LARGEST COMMONWEALTH BATTLEMECH CO." },
    { 1, 5, 4, 0, 26, 127, 11, 1239, "POULSBO", "JUMPING OFF POINT FOR REGIMENTS ATTACKING MARIK" },
    { 1, 10, 3, 0, 13, 95, 4, 879, "TIMBUKTU", "HOME OF THE 11TH ARCTURAN GUARDS" },
    { 1, 5, 1, 1, 71, 77, 11, 3275, "BOUNTIFUL HARVEST", "LARGEST AGRICULTURAL PLANET IN THE COMMONWEALTH" },
    { 1, 5, 1, 0, 64, 104, 7, 2500, "CHUCKCHI III", "LARGE TITANIUM MINING OPERATIONS" },
    { 1, 2, 3, 0, 90, 104, 8, 3256, "SKYE", "PLENTY OF UNSPOILED LANDSCAPE AS WELL AS INDUSTRY" },
    { 1, 7, 4, 1, 93, 98, 7, 2450, "ALEXANDRIA", "WAR RAVAGED FROM STRUGGLES WITH HOUSE KURITA" },
    { 1, 10, 4, 0, 77, 113, 6, 1234, "RAHNE", "A MISERABLE PLACE - 2 SEASONS ALLOW HUMANS OUTSIDE" },
    { 1, 1, 4, 1, 78, 107, 10, 235, "HESPERUS II", "SUPPORTS A LARGE BATTLEMECH FACTORY" },
    { 1, 1, 4, 1, 99, 93, 9, 4535, "PORT MOSEBY", "MAJOR TRADING CENTER - ANYTHING FOR A PRICE" },
    { 1, 5, 4, 0, 92, 109, 24, 2186, "MIZAR", "A PLEASANT RESORT WORLD" },
    { 1, 7, 4, 0, 89, 60, 5, 1543, "SEVREN", "LARGE FISSION CORE MANUFACTURING FACILITIES" },
    { 1, 6, 4, 1, 93, 80, 8, 1453, "CARSE", "CENTER FOR PLASTIC AND PLASTISTEEL MANUFACTURING" },
    { 1, 6, 4, 1, 98, 70, 8, 1009, "KOBE", "MAJOR PRODUCER OF ELECTRONICS AND CHEMICAL ENGINES" },
    { 1, 10, 1, 0, 81, 75, 21, 25, "DUSTBALL", "WHERE THE ELITE SATISFY THEIR MOST WICKED DESIRES" },
    { 1, 7, 3, 1, 94, 73, 7, 987, "SUK II", "MINING WORLD RICH IN METAL ORES" },
    { 1, 11, 3, 0, 79, 54, 8, 1150, "WINFIELD", "AGRICULTURAL WORLD WITH LONG GROWING SEASON" },
    { 1, 12, 2, 0, 69, 49, 12, 5, "ANYWHERE", "A REAL NOWHERE UNLESS YOU'RE A PIRATE" },
    { 1, 5, 4, 1, 92, 61, 9, 879, "TAMAR", "STRONG TRADING AND MANUFACTURING CENTER" },
    { 1, 10, 1, 0, 38, 71, 4, 450, "ANEMBO", "UNREMARKABLE WORLD SCARSE IN EVERYTHING" },
    { 1, 4, 4, 1, 34, 128, 8, 1506, "TIMBIQUI", "MANUFACTURING CENTER RICH IN MINERALS" },
    { 1, 8, 4, 1, 48, 121, 10, 2567, "DIXIE", "KNOWN FOR GOOD FOOD AND WARM HOSPITALITY" },
    { 1, 5, 3, 1, 62, 117, 8, 1323, "ARCADIA", "STONG IN AGRICULTURE AND MANUFACTURING" },
    { 1, 8, 2, 0, 23, 112, 10, 879, "VALLOIRE", "PRODUCER OF THE BEST TEAS IN THE COMMONWEALTH" },
    { 1, 2, 4, 1, 99, 110, 15, 3879, "THORIN", "ANCIENT WORLD RICH IN MINERALS AND PRECIOUS GEMS" },
    { 1, 1, 4, 1, 82, 89, 5, 1879, "GARRISON", "MILITARY TRAINING CENTER AND POST" },
    { 1, 11, 1, 0, 23, 84, 18, 567, "NIANGOL", "PETROLEUM AND ORE PROCESSING CENTER" },
    /* MARIK */
    { 2, 2, 0, 1, 62, 146, 16, 5391, "ATREUS", "CAPITAL OF THE FREE WORLDS LEAGUE" },
    { 2, 5, 2, 1, 79, 132, 8, 1145, "ANGELL II", "ONE OF MARIK'S BIGGEST SOURCES OF WEALTH" },
    { 2, 1, 3, 1, 84, 130, 6, 4780, "MARIK", "WINTER RESIDENCE OF THE CAPTAIN-GENERAL" },
    { 2, 7, 3, 0, 37, 145, 9, 1756, "SILVER", "NAMED FOR ITS LARGE DEPOSITS OF THAT ORE" },
    { 2, 5, 3, 1, 91, 170, 11, 4950, "ANDURIEN", "FAMOUS FOR ITS BOTANNICAL GARDENS" },
    { 2, 5, 4, 1, 97, 113, 28, 3119, "ALULA AUSTRALIS", "MINERAL SOURCE FOR CIREBON, LENGKONG, AND MOSIRO" },
    { 2, 4, 1, 1, 55, 157, 9, 4137, "GIBSON", "AMAZING DIVERSITY OF PEOPLES AND RELIGIONS" },
    { 2, 4, 3, 0, 86, 164, 5, 3399, "MOSIRO", "MOSTLY MOSLEM, STRONG IN ASTROPHYSICS AND THE ARTS" },
    { 2, 2, 4, 1, 88, 153, 15, 1250, "CALLOWAY VI", "LARGE TRADE CENTER WITH BATTLEMECH FACTORIES" },
    { 2, 5, 4, 1, 85, 156, 19, 3972, "ORIENTE", "LUSH, GREEN WORLD OF ROLLING GRASSLAND AND FORESTS" },
    { 2, 11, 4, 0, 92, 140, 6, 2110, "NEW DELOS", "BEAUTIFUL WORLD BUT A DEPRESSED ECONOMY" },
    { 2, 2, 1, 1, 73, 150, 4, 3139, "REGULUS", "HOME OF JOHN 'ICEPICK' MELTON, MAN OF MANY TALENTS" },
    { 2, 10, 1, 0, 51, 167, 8, 2631, "LESNOVO", "OFTEN RAIDED BY BANDITS OF THE MARIAN HEGEMONY" },
    { 2, 2, 4, 1, 80, 123, 3, 2324, "AMITY", "LARGE AND VARIED MANUFACTURING FACILITIES" },
    { 2, 7, 4, 0, 85, 116, 26, 1, "SHILOH", "MAIN EXPORTS INCLUDE WOODCARVINGS AND SILKSCREENS" },
    { 2, 5, 4, 0, 100, 116, 15, 5250, "PROCYON", "ONCE HOME TO THE BRIGADIER MECH CO. - NOW EXTINCT" },
    { 2, 4, 4, 1, 49, 135, 5, 3562, "TAMARIND", "THE TALENT OF THE ARTISTS HERE IS LEGENDARY" },
    { 2, 5, 4, 0, 89, 179, 19, 3592, "CLAYBROOKE", "MAJOR EXPORTS ARE RANCH AND DAIRY PRODUCTS" },
    { 2, 1, 4, 1, 91, 126, 8, 2169, "IRIAN", "HOUSES VAST BATTLEMECH FACTORIES" },
    { 2, 2, 4, 1, 94, 115, 3, 2329, "OLIVER", "MUCH INDUSTRY INCLUDING A MECH PLANT" },
    { 2, 3, 4, 1, 101, 137, 12, 1546, "SUZANO", "FAMOUS FOR ANDO BASS FISHED FROM ITS FROZEN SEAS" },
    { 2, 11, 4, 0, 96, 161, 8, 3491, "GOODNA", "A PLANET FILLED WITH RARE EDIBLE DELICACIES" },
    { 2, 12, 3, 0, 97, 174, 17, 456, "SADURNI", "A FROZEN, BARREN, LIFELESS ROCK - SEE YOU THERE" },
    { 2, 2, 1, 1, 75, 164, 5, 4631, "CIREBON", "LARGE COMPUTER AND AEROSPACE INDUSTRIES" },
    { 2, 8, 4, 0, 73, 121, 12, 3286, "NESTOR", "AGRICULTURAL MOSTLY RICE AND OTHER CEREALS" },
    { 2, 6, 3, 1, 38, 135, 18, 2461, "GRIFFITH", "SMALL BUT IMPORTANT WEAPONS BUSINESS" },
    { 2, 4, 2, 0, 68, 133, 3, 3297, "AUTUMN WIND", "GARDEN PLANET CATERING TO VACATIONERS" },
    { 2, 5, 3, 1, 48, 145, 8, 2416, "CHALOUBA", "PASTORAL BUT WITH GROWING ELECTRONICS INDUSTRY" },
    { 2, 4, 2, 1, 78, 139, 13, 4512, "SOPHIE'S WORLD", "A CENTER FOR THE ARTS AND LEARNING" },
    { 2, 1, 3, 1, 58, 130, 3, 879, "ZORTMAN", "CENTER FOR TECHNOLOGY RESEARCH" },
    /* LIAO */
    { 3, 2, 0, 1, 105, 156, 8, 4796, "SIAN", "CAPITAL OF THE CAPELLAN CONFEDERATION" },
    { 3, 2, 4, 1, 101, 165, 2, 3792, "BETELGEUSE", "MAJOR INDUSTRIAL CENTER INCLUDING A MECH COMPLEX" },
    { 3, 5, 4, 0, 103, 172, 6, 2186, "BUENOS AIRES", "SUBTERRANEAN AND OFFSHORE HYDROPONIC AGRICULTURE" },
    { 3, 1, 3, 1, 107, 164, 7, 3467, "GRAND BASE", "MILITARY STAGING, TRAINING, AND REPAIR FACILITY" },
    { 3, 2, 3, 1, 115, 170, 3, 4514, "MENKE", "HOME OF MCCARRON'S ARMORED CAVALRY" },
    { 3, 8, 4, 0, 102, 178, 8, 3267, "TURIN", "NOTED FOR ITS HORSES AND SPECIAL CATTLE" },
    { 3, 2, 4, 1, 119, 124, 6, 5279, "TIKONOV", "LARGEST MECH PRODUCTION CENTER IN CAPELLAN SPACE" },
    { 3, 5, 3, 1, 104, 127, 4, 4261, "ALDEBARAN", "MAJOR COMMERCIAL AND INDUSTRIAL CENTER" },
    { 3, 8, 4, 0, 112, 122, 12, 1817, "BHARAT", "A PLANETWIDE HUNTING PRESERVE" },
    { 3, 5, 4, 1, 103, 119, 7, 4573, "KEID", "MANY MILITARY, TRAINING AND RESEARCH FACILITIES" },
    { 3, 2, 3, 1, 106, 125, 8, 5918, "NANKING", "HOME OF THE WARRIOR HOUSE DAIDACHI REGIMENT" },
    { 3, 1, 4, 1, 114, 126, 21, 2139, "NEW HESSEN", "MAIN RECRUITING AND TRAINING CENTER FOR HOUSE LIAO" },
    { 3, 5, 3, 0, 100, 128, 3, 964, "TALL TREES", "GENETIC RESEARCH FACILITY WHICH DEVELOPED NUPLAGUE" },
    { 3, 2, 1, 1, 111, 149, 7, 5375, "CAPELLA", "HQ FOR CERES METALS AND CAPELLAN COMMONALITY BANK" },
    { 3, 1, 4, 1, 117, 147, 3, 4227, "ARES", "FREE PORT, ALSO HOUSES A MECH FACTORY" },
    { 3, 5, 4, 0, 95, 149, 10, 3298, "BITHINIA", "PLANETWIDE ENTERTAINMENT CENTER - STEEL INDUSTRY" },
    { 3, 4, 3, 0, 98, 154, 12, 1, "EXEDOR", "LIAO PERSONAL TREASURES GUARDED BY CRACK TROOPS" },
    { 3, 10, 3, 0, 118, 150, 3, 1, "NECROMO", "LIAO DROPSHIP REPAIR FACILITY" },
    { 3, 8, 3, 0, 105, 146, 10, 3871, "RABALLA", "HOUSES MAJOR AEROSPACE SUPPORT INSTALLATION" },
    { 3, 2, 4, 1, 107, 135, 4, 4725, "STYK", "2ND LARGEST TRADING AND INDUSTIRAL CENTER" },
    { 3, 5, 3, 0, 99, 144, 4, 4185, "TSINGHAI", "BEST KNOWN FOR ITS WINES, ALSO URANIUM DEPOSITS" },
    { 3, 6, 3, 1, 122, 159, 9, 4128, "WARLOCK", "MILITARY RESEARCH AND DEVELOPMENT CENTER" },
    { 3, 9, 3, 0, 116, 138, 15, 2153, "MATSU", "PRECIOUS METALS MINING CENTER" },
    { 3, 1, 4, 0, 123, 177, 5, 1549, "ZANZIBAR", "FAMOUS BLACK MARKET - ANYTHING CAN BE BOUGHT HERE" },
    { 3, 5, 3, 1, 116, 155, 7, 3481, "MILOS", "AGRICULUTRAL WORLD OF SOME STRATEGIC IMPORTANCE" },
    /* DAVION */
    { 4, 2, 0, 1, 152, 135, 7, 5876, "NEW AVALON", "CAPITAL OF THE FEDERATED SUNS" },
    { 4, 3, 4, 1, 143, 163, 4, 3682, "NEW SYRTIS", "MILITARY CAPITAL OF THE CAPELLAN MARCH" },
    { 4, 2, 3, 1, 146, 123, 7, 3428, "ROBINSON", "MILITARY CAPITAL OF THE TERRAN MARCH" },
    { 4, 4, 4, 1, 171, 103, 22, 1426, "KESAI IV", "STRATEGIC MILITARY CENTER AND NOTHING ELSE" },
    { 4, 1, 3, 1, 158, 139, 11, 3527, "GALAX", "MAJOR MINING AND INDUSTRIAL CENTER" },
    { 4, 8, 4, 1, 123, 116, 8, 2163, "MALLORY'S WORLD", "ONCE PLENTIFUL AGRI-WORLD NOW WAR TORN" },
    { 4, 1, 3, 0, 131, 141, 10, 1567, "KATHIL", "MAJOR JUMPSHIP AND DROPSHIP FACILITIES" },
    { 4, 2, 4, 1, 129, 151, 3, 1004, "REDFIELD", "SUCH A CONSTANT BATTLEFIELD NOTHING ELSE HAPPENS" },
    { 4, 11, 1, 0, 215, 125, 7, 478, "OKEFENOKEE", "RICH PETROLEUM DEPOSITS JUST DISCOVERED" },
    { 4, 8, 1, 0, 176, 126, 6, 2145, "GAMBLER", "ENTERTAINMENT WORLD WITH SOME INDUSTRY" },
    { 4, 2, 4, 1, 140, 111, 6, 3691, "MARDUK", "HOME OF THE NORSE BATTLEMECH WORKS" },
    { 4, 10, 0, 0, 154, 108, 12, 50, "ANDER'S MOON", "SMALL BACKWATER WORLD MOSTLY AGRICULTURAL" },
    { 4, 10, 1, 0, 150, 174, 23, 1598, "HYALITE", "STRONG CHEMICAL INDUSTRIES" },
    { 4, 2, 4, 1, 182, 103, 7, 3251, "TANCREDI IV", "STRONG MINING AND INDUSTRIAL CENTER" },
    { 4, 4, 1, 0, 152, 154, 21, 1325, "HOBBS", "GIANT CAVE SYSTEMS HERE USED AS WAREHOUSES" },
    { 4, 8, 4, 1, 122, 155, 7, 2381, "KITTERY", "INHOSPITABLE JUNGLE WORLD, NATIVES IN REBELLION" },
    { 4, 10, 1, 0, 193, 159, 21, 1988, "GREAT GORGE", "NICE WORLD RICH IN MINERALS ON THE EDGE OF NOWHERE" },
    { 4, 4, 4, 1, 108, 116, 7, 2349, "CAPH", "MAJOR CONNECTION BETWEEN DAVION AND STEINER SPACE" },
    { 4, 5, 3, 0, 153, 114, 8, 1263, "HOFF", "HOUSES THE FRIDEN AEROSPACE RESEARCH FACILITY" },
    { 4, 10, 0, 0, 184, 140, 4, 1752, "BAXLEY", "A REAL BACKWATER WORLD OF ABSOLUTLY NO IMPORTANCE" },
    { 4, 6, 3, 1, 189, 112, 4, 1492, "GREELY", "RECENTLY REBUILT INTO A MILITARY CENTER" },
    { 4, 8, 1, 0, 200, 137, 7, 1536, "COGDELL", "AGRI-WORLD IN DEEP POLITICAL TURMOIL" },
    { 4, 11, 4, 0, 126, 171, 12, 899, "FRAZER", "LARGE PRODUCER OF RICE, SOME PETROLEUM" },
    { 4, 4, 4, 1, 122, 139, 3, 2157, "MORAVIAN", "MINING INDUSTRY SMASHED BY WAR, DEPRESSED ECONOMY" },
    { 4, 5, 4, 1, 115, 130, 4, 2349, "NEW ARAGON", "CAPTURED IN 2832, HOUSE LIAO STILL CLAIMS IT" },
    { 4, 12, 1, 0, 168, 153, 12, 1389, "NOATAK", "KNOWN FOR ITS WHALES, SEALS, AND AQUATIC LIFE" },
    { 4, 2, 3, 1, 138, 130, 5, 3689, "BEECHER", "STRONG INDUSTRY AND AGRICULTURE, EXCELLENT WINES" },
    { 4, 5, 4, 1, 135, 117, 12, 2975, "XHOSA VII", "AEROSPACE INDUSTRY SOMEWHAT DEPRESSED BY WAR" },
    { 4, 9, 4, 0, 117, 163, 12, 21, "IMMENSTADT", "COLD MUCH OF THE YEAR, STRONG HYDROPONIC INDUSTRY" },
    { 4, 11, 2, 0, 205, 114, 14, 3215, "DELACAMBRE", "AGRICULTURAL WORLD SUPPORTING SEVERAL NEAR PLANETS" },
    { 4, 10, 0, 0, 208, 228, 12, 50, "ANDER'S MOON", "SMALL BACKWATER WORLD MOSTLY AGRICULTURAL" },
};
_Static_assert(sizeof(planets) / sizeof(planets[0]) == CAMPAIGN_PLANET_COUNT, "Primary planet count");

static void InitializePlanets(void)
{
    /* 6694 uses one-based planet numbers here to express its near pointers.
     * Keep the authored order within each House. ANDER'S MOON is only in 6570. */
    static const uint8_t travelOrder[] = {
        /* KURITA */
        25, 21, 14, 17, 29, 15, 6, 20, 12, 18, 7, 16, 23, 30, 1,
        10, 9, 4, 11, 2, 13, 3, 22, 24, 19, 27, 5, 8, 26, 28,
        /* STEINER */
        33, 40, 53, 51, 56, 37, 46, 38, 34, 55, 32, 48, 59, 42, 47,
        44, 60, 43, 35, 41, 45, 39, 49, 52, 31, 58, 54, 36, 57, 50,
        /* MARIK */
        66, 74, 65, 62, 61, 87, 69, 88, 84, 78, 67, 82, 86, 79, 73,
        63, 68, 85, 71, 80, 70, 76, 72, 83, 75, 64, 89, 81, 77, 90,
        /* LIAO */
        98, 105, 92, 99, 106, 93, 104, 107, 94, 100, 113, 95, 115, 101, 108,
        102, 109, 91, 110, 103, 97, 111, 96, 112, 114,
        /* DAVION */
        127, 135, 142, 133, 137, 145, 138, 120, 125, 132, 136, 130, 134, 128, 144,
        122, 119, 131, 121, 126, 139, 140, 116, 117, 141, 124, 123, 118, 129, 143,
    };
    _Static_assert(sizeof(travelOrder) == TRAVEL_PLANET_DIRECTORY_COUNT, "Travel directory count");

    size_t cursor = 0;
    for (unsigned i = 0; i < CAMPAIGN_PLANET_COUNT; ++i)
    {
        const PlanetDefinition *planet = &planets[i];
        MwPlanetHeader header = {
            i + 1, planet->house, planet->landscapeAndMarket, planet->maximumMissionType,
            planet->facility, planet->x, planet->y, planet->travelTimeWeight,
            { (uint8_t)planet->populationMillions, planet->populationMillions >> 8 }
        };
        size_t nameBytes = strlen(planet->name) + 1;
        size_t descriptionBytes = strlen(planet->description) + 1;
        assert(cursor + sizeof(header) + nameBytes + descriptionBytes <= sizeof(planetRecordStorage));
        planetRecordOffsets[i] = PLANET_RECORDS_START + cursor;
        memcpy(planetRecordStorage + cursor, &header, sizeof(header));
        cursor += sizeof(header);
        memcpy(planetRecordStorage + cursor, planet->name, nameBytes);
        cursor += nameBytes;
        memcpy(planetRecordStorage + cursor, planet->description, descriptionBytes);
        cursor += descriptionBytes;
    }
    assert(cursor == sizeof(planetRecordStorage));
    for (unsigned i = 0; i < TRAVEL_PLANET_DIRECTORY_COUNT; ++i)
        alphabeticPlanetRecordOffsets[i] = planetRecordOffsets[travelOrder[i] - 1];
}

/* 9121 has a null entry for the commander. Each definition at 9177 has a
 * portrait, two initial ratings, a fixed eleven-byte name and dialogue. */
static const struct
{
    MwPilotDefinitionPrefix prefix;
    const char *dialogue;
} pilots[] = {
    { { 1, 0, 0, "ELLI GUJAR" }, "I'M JUST STARTING\rOUT BUT I'M LOYAL\rAND I WORK HARD." },
    { { 1, 1, 0, "KAREN BLAK" }, "DON'T HAVE MUCH\rEXPERIENCE BUT I\rCAN SHOOT STRAIGHT." },
    { { 2, 0, 0, "TARIS REN " }, "I SAY NO JOB'S\rTOO TOUGH AND NO\rFEE TOO HIGH." },
    { { 2, 1, 0, "TJ        " }, "JUST SHOW ME WHERE\rTO SHOOT AND I'LL\rDO THE REST." },
    { { 3, 0, 1, "D. SAJAK  " }, "D IS FOR DESIRE.\rTELL ANYONE AND\rI'LL KILL YOU." },
    { { 3, 1, 0, "PAM NORTH " }, "MY LAST TOUR WAS\rWITH THE 12TH\rVEGAN RANGERS." },
    { { 4, 1, 2, "TARA ELLIS" }, "LAST TOUR, I WORKED\rA GRIFFEN FOR THE\rERIDANI LIGHT HORSE." },
    { { 4, 2, 1, "A. MORRIS " }, "I HAD MY LOCUST\rSHOT OUT FROM\rUNDER ME IN\rA KURITA RAID." },
    { { 5, 1, 2, "ILSA MARN " }, "I'M NO STRANGER\rTO...HOW SHALL I\rPUT IT...\rCOVERT OPERATIONS." },
    { { 5, 2, 1, "ARA       " }, "NO LAST NAME,\rJUST ARA, AND MECHS\rAREN'T MY ONLY\rSPECIALTY." },
    { { 6, 1, 2, "S. MILLER " }, "I PRACTICALLY GREW\rUP IN THE 3RD RECON\rCOMPANY." },
    { { 6, 2, 1, "ROSE ARTZ " }, "I LAST DROVE A\rTHUNDERBOLT FOR\rTHE ERIDANI\rLIGHT HORSE." },
    { { 7, 2, 3, "JJ KITTER " }, "SPENT SOME TIME\rWITH THE WACO \rRANGERS AND\rMILLER'S MARAUDERS." },
    { { 7, 3, 2, "EMMA MEYER" }, "I'VE WORKED RECON\rAND STRIKE LANCES\rFOR BRION'S LEGION." },
    { { 8, 2, 3, "ERIN FALLS" }, "THERE ISN'T ANY\rMECH I CAN'T\rMASTER." },
    { { 8, 3, 3, "A. CHU LAI" }, "RAN A JAVELIN FOR\rWINSTON'S SCOUT\rLANCE IN THE WACO\rRANGERS." },
    { { 9, 3, 2, "ZERA TITH " }, "I'VE BEEN AROUND,\rLAST GIG WAS HELMAR\rVALASEK\r- THE BANDIT KING." },
    { { 9, 3, 3, "CHANEY TI " }, "I WORKED FOR THE\rBLACK WIDOW.\r'NUFF SAID." },
    { { 10, 0, 0, "BOB TRUE  " }, "I KNOW MY WAY\rAROUND MECHS AND\rI'VE SEEN MY SHARE\rOF BATTLES." },
    { { 10, 1, 0, "TED HEGEL " }, "HAD A BRUSH WITH\rTHE WIDOW. NOW I\rNEED ANOTHER MECH." },
    { { 11, 0, 0, "TIM SEERS " }, "I USED TO BE\rINFANTRY BUT I'M\rMOVING UP." },
    { { 11, 0, 1, "Z. RODGERS" }, "I USED TO WORK TECH\rFOR RICHARD'S\rPANZER BRIGADE." },
    { { 12, 0, 1, "T.D. BENTE" }, "PUT A MECH UNDER\rME AND I'LL KICK\rSOME TAIL." },
    { { 12, 1, 0, "T. RICH   " }, "I LEARNED A THING\rOR TWO WITH HANSEN'S\rROUGH RIDERS." },
    { { 13, 1, 1, "JOHN ZOE  " }, "MY LAST GIG WAS WITH\rWOLF'S DRAGOONS." },
    { { 13, 1, 2, "KELLY T.  " }, "IF YOU'VE GOT THE\rMONEY, I'VE GOT\rTHE TIME." },
    { { 14, 2, 1, "KINJI TSI " }, "I FOLLOW BUSHIDO,\rTHE WAY OF THE\rWARRIOR." },
    { { 14, 1, 1, "BILLY CHOW" }, "GET ME OFF THIS\rROCK AND I'LL FIGHT\rANYTHING." },
    { { 15, 1, 2, "ALEX VEER " }, "I GOT MY TRAINING ON\rSOLARIS, THE GAME\rWORLD." },
    { { 15, 2, 1, "PETE RYAN " }, "FORTUNE COOKIE I GOT\rTODAY SAID TAKE ANY\rDEAL. NAME IT." },
    { { 16, 1, 2, "B. HENDRIK" }, "STARTED WITH\rNARHAL'S RAIDERS,\rBUT I'VE KICKED\rAROUND." },
    { { 16, 2, 1, "A. COOPER " }, "TRAINED IN THE\rFEDERATED SUNS BUT\rI'VE BEEN AROUND\rSINCE." },
    { { 17, 2, 2, "TRICKY NIK" }, "EVER HEAR OF REDJAK\rRYAN? I DID SOME\rFIGHTING FOR HIM." },
    { { 17, 2, 2, "KILLER    " }, "I WANT TO BURN\rVILLAGES, EAT DEAD,\rBURNT BODIES,\rKILL, KILL..." },
    { { 18, 2, 3, "R. TORSAK " }, "DROVE A MARAUDER\rFOR THE 21ST\rCENTAURI LANCERS." },
    { { 18, 3, 2, "G. LOFALL " }, "I'LL WARN YOU, I\rPARTY HARD, BUT\rTHEN, I FIGHT HARD." },
    { { 19, 2, 3, "DARC HORSE" }, "I WORK ALONE OR WITH\rTEAM BANZAI, MAYBE\rWITH YOU." },
    { { 19, 3, 2, "JIM EAGLE " }, "LINDON'S COMPANY,\rRECON LANCE, WAS MY\rLAST TOUR." },
    { { 20, 2, 3, "TANK SMITH" }, "I PREFER ASSAULT\rSIZE MECHS, BUT\rTHEN, DON'T WE ALL." },
    { { 20, 2, 3, "KEVIN CALL" }, "THE GREY DEATH\rLEGION IS WHERE I\rLEARNED TO FIGHT." },
    { { 21, 3, 3, "J. HOLMAAS" }, "I'VE WORKED WITH\rTHE BEST AND SO\rHAVE THEY." },
    { { 21, 3, 3, "NASTY BILL" }, "I GOT MY NICKNAME\rFROM MY FIGHTING\rSTYLE. I WIN." },
};
_Static_assert(sizeof(pilots) / sizeof(pilots[0]) + 1 == CAMPAIGN_PILOT_ID_COUNT, "Pilot ID count");

static void InitializePilots(void)
{
    pilotDefinitionOffsets[0] = 0;
    pilotDefinitions[0] = NULL;
    pilotDialogue[0] = NULL;
    size_t cursor = 0;
    for (unsigned id = 1; id < CAMPAIGN_PILOT_ID_COUNT; ++id)
    {
        const MwPilotDefinitionPrefix *prefix = &pilots[id - 1].prefix;
        const char *dialogue = pilots[id - 1].dialogue;
        size_t dialogueBytes = strlen(dialogue) + 1;
        assert(cursor + sizeof(*prefix) + dialogueBytes <= sizeof(pilotDefinitionStorage));
        pilotDefinitionOffsets[id] = PILOT_DEFINITIONS_START + cursor;
        memcpy(pilotDefinitionStorage + cursor, prefix, sizeof(*prefix));
        pilotDefinitions[id] = (const MwPilotDefinitionPrefix *)(pilotDefinitionStorage + cursor);
        cursor += sizeof(*prefix);
        memcpy(pilotDefinitionStorage + cursor, dialogue, dialogueBytes);
        pilotDialogue[id] = (const char *)(pilotDefinitionStorage + cursor);
        cursor += dialogueBytes;
    }
    assert(cursor == sizeof(pilotDefinitionStorage));
}

/* 8A69. Offers retain the actual near offset in GAM files. The scenario
 * byte skips 28 and 29, so it cannot be derived from the list position. */
static const struct
{
    CampaignMissionDescriptionHeader header;
    const char *objective;
} missions[] = {
    { { 1, 5 }, "GARRISON DUTY" },
    { { 2, 5 }, "GENERAL SECURITY DUTY" },
    { { 3, 5 }, "DEFENSE OF A WATER FACTORY" },
    { { 4, 5 }, "DEFENSE OF A WEAPONS FACTORY" },
    { { 5, 5 }, "DEFENSE OF A FUEL DUMP" },
    { { 6, 5 }, "DEFENSE OF FIELD COM UNIT" },
    { { 7, 5 }, "DEFENSE OF A SUPPLY DEPOT" },
    { { 8, 5 }, "DEFENSE OF LANDING FACILITIES" },
    { { 9, 1 }, "SUPPRESSION OF REBELLION" },
    { { 10, 5 }, "TEMPORARY RELIEF OF FORCES" },
    { { 11, 7 }, "RESCUE OF A KIDNAP VICTIM" },
    { { 12, 7 }, "RESCUE OF HOSTAGES" },
    { { 13, 7 }, "RETRIEVAL OF STOLEN PROPERTY" },
    { { 14, 7 }, "RETRIEVAL OF CAPTURED MECHS" },
    { { 15, 6 }, "AN EXTENDED OFFENSIVE CAMPAIGN" },
    { { 16, 6 }, "AN EXTENDED DEFENSIVE CAMPAIGN" },
    { { 17, 1 }, "A PLANETARY ASSUALT" },
    { { 18, 6 }, "AN EXTENDED SIEGE CAMPAIGN" },
    { { 19, 3 }, "RELIEF OF ENGAGED FORCES" },
    { { 20, 2 }, "A RECONNAISSANCE RAID" },
    { { 21, 1 }, "A DIVERSIONARY RAID" },
    { { 22, 3 }, "CONTAINMENT OF SECURITY FORCES" },
    { { 23, 4 }, "DESTRUCTION OF A WATER FACTORY" },
    { { 24, 4 }, "DISABLING OF A WEAPONS FACTORY" },
    { { 25, 4 }, "DESTRUCTION OF A FUEL DUMP" },
    { { 26, 4 }, "DESTRUCTION OF AN AMMO DUMP" },
    { { 27, 4 }, "DISABLING OF A FIELD COM CENTER" },
    { { 30, 1 }, "ELIMINATION OF GARRISON FORCES" },
    { { 31, 4 }, "DESTROYING STOLEN PROTOTYPES" },
    { { 32, 4 }, "DESTRUCTION OF MECH FACILITIES" },
    { { 33, 1 }, "ELIMINATION OF SECURITY FORCES" },
    { { 34, 4 }, "DESTRUCTION OF PORT FACILITIES" },
    { { 35, 7 }, "CAPTURE OF AMMO AND MECH PARTS" },
    { { 36, 4 }, "PARTICIPATING IN HOSTAGE RAID" },
};
_Static_assert(sizeof(missions) / sizeof(missions[0]) == MISSION_DESCRIPTION_LIST_WORDS, "Mission count");

void MwInitializeCampaignDirectories(void)
{
    InitializePlanets();
    InitializePilots();

    /* 8A1B points into 8A25. Major campaigns precede raids in storage. */
    static const uint8_t maximumIndices[] = { 0, 9, 3, 14, 4 };
    static const uint16_t lists[] = {
        0, MISSION_DESCRIPTION_LIST_START, MISSION_DESCRIPTION_LIST_START + 10 * 2,
        MISSION_DESCRIPTION_LIST_START + 19 * 2, MISSION_DESCRIPTION_LIST_START + 14 * 2
    };
    memcpy(missionDescriptionMaximumIndicesByCategory, maximumIndices, sizeof(maximumIndices));
    memcpy(missionDescriptionListOffsetsByCategory, lists, sizeof(lists));
    size_t cursor = 0;
    for (unsigned i = 0; i < MISSION_DESCRIPTION_LIST_WORDS; ++i)
    {
        size_t objectiveBytes = strlen(missions[i].objective) + 1;
        assert(cursor + sizeof(missions[i].header) + objectiveBytes <= sizeof(missionDescriptionStorage));
        missionDescriptionListEntries[i] = MISSION_DESCRIPTION_STORAGE_START + cursor;
        memcpy(missionDescriptionStorage + cursor, &missions[i].header, sizeof(missions[i].header));
        cursor += sizeof(missions[i].header);
        memcpy(missionDescriptionStorage + cursor, missions[i].objective, objectiveBytes);
        cursor += objectiveBytes;
    }
    assert(cursor == sizeof(missionDescriptionStorage));
}
