#include "words.h"
#include <stdlib.h>
#include <time.h>

/*
 * MonkeyType-style common English word list (200 words).
 * Short, common words that flow naturally when typed in sequence.
 */
static const char *word_list[] = {
    "the",       "be",        "of",        "and",       "a",
    "to",        "in",        "he",        "have",      "it",
    "that",      "for",       "they",      "I",         "with",
    "as",        "not",       "on",        "she",       "at",
    "by",        "this",      "we",        "you",       "do",
    "but",       "from",      "or",        "which",     "one",
    "would",     "all",       "will",      "there",     "say",
    "who",       "make",      "when",      "can",       "more",
    "if",        "no",        "man",       "out",       "other",
    "so",        "what",      "time",      "up",        "go",
    "about",     "than",      "into",      "could",     "state",
    "only",      "new",       "year",      "some",      "take",
    "come",      "these",     "know",      "see",       "use",
    "get",       "like",      "then",      "first",     "any",
    "work",      "now",       "may",       "such",      "give",
    "over",      "think",     "most",      "even",      "find",
    "day",       "also",      "after",     "way",       "many",
    "must",      "look",      "before",    "great",     "back",
    "through",   "long",      "where",     "much",      "should",
    "well",      "people",    "down",      "own",       "just",
    "because",   "good",      "each",      "those",     "feel",
    "seem",      "how",       "high",      "too",       "place",
    "little",    "world",     "very",      "still",     "nation",
    "hand",      "old",       "life",      "tell",      "write",
    "become",    "here",      "show",      "house",     "both",
    "between",   "need",      "mean",      "call",      "develop",
    "under",     "keep",      "eye",       "never",     "last",
    "let",       "thought",   "city",      "tree",      "cross",
    "farm",      "hard",      "start",     "might",     "story",
    "far",       "sea",       "draw",      "left",      "late",
    "run",       "while",     "press",     "close",     "night",
    "real",      "leave",     "few",       "north",     "plan",
    "open",      "page",      "learn",     "change",    "play",
    "move",      "live",      "believe",   "hold",      "bring",
    "happen",    "next",      "without",   "turn",      "end",
    "port",      "large",     "help",      "low",       "line",
    "differ",    "home",      "read",      "try",       "us",
    "again",     "animal",    "point",     "mother",    "light",
    "answer",    "found",     "study",     "head",      "food",
    "stand",     "own",       "school",    "grow",      "name",
};

#define WORD_COUNT ((int)(sizeof(word_list) / sizeof(word_list[0])))

void words_init(void) {
    srand((unsigned int)time(NULL));
}

const char *words_get_random(void) {
    return word_list[rand() % WORD_COUNT];
}
