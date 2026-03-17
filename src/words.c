#include "words.h"
#include <stdlib.h>
#include <time.h>

static const char *word_list[] = {
    "the",      "be",       "to",       "of",       "and",
    "a",        "in",       "that",     "have",     "it",
    "for",      "not",      "on",       "with",     "he",
    "as",       "you",      "do",       "at",       "this",
    "but",      "his",      "by",       "from",     "they",
    "we",       "say",      "her",      "she",      "or",
    "an",       "will",     "my",       "one",      "all",
    "would",    "there",    "their",    "what",     "so",
    "up",       "out",      "if",       "about",    "who",
    "get",      "which",    "go",       "me",       "when",
    "make",     "can",      "like",     "time",     "no",
    "just",     "him",      "know",     "take",     "people",
    "into",     "year",     "your",     "good",     "some",
    "could",    "them",     "see",      "other",    "than",
    "then",     "now",      "look",     "only",     "come",
    "its",      "over",     "think",    "also",     "back",
    "after",    "use",      "two",      "how",      "our",
    "work",     "first",    "well",     "way",      "even",
    "new",      "want",     "because",  "any",      "these",
    "give",     "day",      "most",     "us",       "great",
    "between",  "need",     "large",    "often",    "right",
    "still",    "must",     "own",      "too",      "each",
    "long",     "world",    "hand",     "high",     "part",
    "place",    "small",    "through",  "write",    "down",
    "should",   "change",   "never",    "where",    "begin",
    "always",   "move",     "every",    "light",    "under",
    "keep",     "last",     "city",     "real",     "left",
    "life",     "both",     "play",     "close",    "night",
    "point",    "form",     "very",     "much",     "mean",
    "old",      "three",    "same",     "tell",     "does",
    "made",     "eye",      "find",     "here",     "again",
    "many",     "help",     "before",   "line",     "turn",
    "home",     "run",      "away",     "while",    "end",
    "read",     "try",      "may",      "might",    "near",
    "hard",     "open",     "seem",     "next",     "walk",
    "ease",     "start",    "head",     "learn",    "school",
    "face",     "word",     "group",    "heart",    "music",
    "food",     "kind",     "name",     "body",     "young",
    "side",     "feet",     "car",      "along",    "without",
    "put",      "set",      "house",    "number",   "against",
    "state",    "area",     "feel",     "fact",     "upon",
    "such",     "been",     "thing",    "much",     "done",
    "being",    "another",  "above",    "call",     "bring",
    "full",     "show",     "early",    "idea",     "soon",
    "once",     "hold",     "less",     "live",     "free",
    "reach",    "store",    "street",   "power",    "until",
};

#define WORD_COUNT ((int)(sizeof(word_list) / sizeof(word_list[0])))

void words_init(void) {
    srand((unsigned int)time(NULL));
}

const char *words_get_random(void) {
    return word_list[rand() % WORD_COUNT];
}
