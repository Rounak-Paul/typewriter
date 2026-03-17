#ifndef WORDS_H
#define WORDS_H

/* Initialize the word list RNG */
void words_init(void);

/* Return a pointer to a random word (do not free) */
const char *words_get_random(void);

#endif
