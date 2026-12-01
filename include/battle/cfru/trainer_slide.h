#ifndef POKEPLATINUM_CFRU_TRAINER_SLIDE_H
#define POKEPLATINUM_CFRU_TRAINER_SLIDE_H


struct String;

BOOL Cfru_TrainerSlide(void *system, u8 *ctx, int battler, BOOL dynamax);
void Cfru_ReadSlideMessage(int key, struct String *dest);

#endif
