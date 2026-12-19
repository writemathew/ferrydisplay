// Recipes page data (10.1" board, BOARD_RECIPES). Mat, 2026-12-13.
// The family book comes from recipes_book.h, made by tools/genrecipes.py from a JSON kept in tools/private/
// (family content: not in git, like the private quotes). Without it the page shows the one-recipe sample below,
// so public and CI builds still compile. Later the book will load from the TF card instead (RECIPES.md).
#pragma once

struct Recipe {
  const char* title; const char* from; const char* meta; const char* caption;
  uint8_t sec, flag; uint16_t page;            // flag: 0 none, 1 keepsake only, 2 incomplete card, 3 check food safety
  const char* const* ing; uint8_t ni;          // as printed; "#Heading" = sub-heading
  const char* const* steps; uint8_t ns;
  const char* const* notes; uint8_t nn;
};

#if __has_include("recipes_book.h")
#include "recipes_book.h"
#else
#define REC_BOOK 0
static const char* const REC_BOOK_TITLE = "Recipes";
static const char* const REC_BOOK_VERSION = "sample";
static const int REC_NSEC = 1;
static const char* const REC_SECS[] = {"Sample"};
static const char* const RI0[] = {"4 cups rhubarb, sliced", "1 cup sugar", "3 tbsp flour", "#Topping", "1 cup rolled oats", "1 cup brown sugar", "\xC2\xBD" " cup flour", "\xC2\xBD" " cup butter, cold"};
static const char* const RS0[] = {"Heat the oven to 350\xC2\xB0" "F. Butter a 9 in square dish.", "Toss the rhubarb with the sugar and flour. Spread in the dish.",
                                  "Rub the topping together to crumbs and scatter on top.", "Bake 40 minutes, until bubbling at the edges."};
static const char* const RN0[] = {"Sample recipe for builds without the family book."};
static const Recipe REC_LIST[] = {
  {"Rhubarb crisp", "Sample", "OVEN 350\xC2\xB0" "F \xC2\xB7 BAKE 40 minutes", "", 0, 0, 0, RI0, 8, RS0, 4, RN0, 1},
};
static const int REC_N = 1;
#endif
