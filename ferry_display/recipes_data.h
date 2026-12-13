// Recipes page sample set (10.1" board, BOARD_RECIPES). Mat, 2026-12-13.
// Titles, categories and contributors from the 21 cards transcribed in the project doc RECIPE-CARDS.md
// (from Recipes.pub, 2026-12-10). One full recipe (hot crab dip) shows the recipe and cooking views.
// NOT CHECKED: no one has compared these against the cards yet ("checked_by" empty). The real set will be
// read from recipe.json files on the TF card (format in RECIPES.md); this table is for the simulator and tour.
#pragma once

struct RecipeTitle { const char* title; uint8_t cat; const char* from; uint8_t flag; };   // flag: 0 none, 1 keepsake only, 2 incomplete card
static const char* const REC_CATS[8] = {"All", "Appetizers", "Bread", "Mains", "Sides", "Sauces", "Sweets", "Preserves"};
static const RecipeTitle REC_LIST[] = {
  {"Hot crab dip", 1, "Barb", 0},
  {"Party mix (Nuts & Bolts)", 1, "", 0},
  {"Bran muffins", 2, "Marcie", 1},
  {"Cranberry pumpkin bread", 2, "", 0},
  {"Chicken & rice casserole", 3, "", 0},
  {"Suzanne's tuna casserole", 3, "Suzanne", 2},
  {"Shelley's chicken lasagna", 3, "Shelley", 0},
  {"Baked beans", 4, "Mom", 0},
  {"Onion roasted potatoes", 4, "", 0},
  {"Grandma's turkey stuffing", 4, "Grandma", 0},
  {"Hot hot mustard", 5, "", 0},
  {"Mushroom gravy", 5, "Jessica", 0},
  {"Tangy mustard ham glaze", 5, "", 0},
  {"Applesauce fruit cake", 6, "Grandma Mooney", 2},
  {"No-egg applesauce cake", 6, "Grandma Mooney", 0},
  {"Easy cobbler", 6, "", 0},
  {"Corn relish", 7, "G. Mooney", 1},
  {"Dilly beans", 7, "Mom", 1},
  {"Easy dill pickles", 7, "G. Mooney", 1},
  {"Pear honey", 7, "", 1},
  {"Pickled peppers", 7, "Jim's mother", 1},
};
static const int REC_N = sizeof(REC_LIST) / sizeof(REC_LIST[0]);

// One full recipe: three layers (as written, updated, changes), per RECIPES.md.
struct RecIng { float qty; const char* unit; const char* grams; const char* item; };   // qty 0 = no amount ("dash")
struct RecStep { const char* text; const char* need; int timerMin; };
static const char* const REC0_AS_WRITTEN =
  "Hot Crab Dip\nFrom the kitchen of Barb\n\n1 - 8 oz. pkg. cream cheese\n1 - 6 1/2 oz. can crab (or fresh)\n1/2 tsp. horseradish\n1 T. milk\n"
  "1/4 tsp. salt, dash of pepper\n1 T. chopped onion\n1/3 c. toasted, sliced almonds\n\nBlend cheese + milk. Add remaining ingredients. Spoon into "
  "ovenproof dish. Sprinkle with almonds. Bake at 375\xC2\xB0 15 min. Serve hot with snack crackers.";
static const RecIng REC0_ING[] = {
  {8, "oz", "227 g", "cream cheese, softened"},
  {1, "Tbsp", "", "milk"},
  {6.5f, "oz", "184 g", "crab, drained (or fresh)"},
  {1, "Tbsp", "", "onion, chopped"},
  {0.5f, "tsp", "", "horseradish"},
  {0.25f, "tsp", "", "salt, and a dash of pepper"},
  {0.3333f, "cup", "", "sliced almonds, toasted"},
};
static const int REC0_NI = sizeof(REC0_ING) / sizeof(REC0_ING[0]);
static const RecStep REC0_STEPS[] = {
  {"Heat the oven to 375\xC2\xB0" "F.", "", 0},
  {"Blend the cream cheese and milk until smooth.", "8 oz cream cheese \xC2\xB7 1 Tbsp milk", 0},
  {"Stir in the crab, onion, horseradish, salt and pepper.", "6.5 oz crab \xC2\xB7 1 Tbsp onion \xC2\xB7 \xC2\xBD tsp horseradish \xC2\xB7 \xC2\xBC tsp salt", 0},
  {"Spoon into an ovenproof dish. Sprinkle with the almonds.", "1/3 cup toasted sliced almonds", 0},
  {"Bake 15 min. Serve hot with crackers.", "", 15},
};
static const int REC0_NS = sizeof(REC0_STEPS) / sizeof(REC0_STEPS[0]);
static const char* const REC0_CHANGES = "Changed from the card: units written out, one action per step, oven on first.";
