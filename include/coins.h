#ifndef POKEPLATINUM_COINS_H
#define POKEPLATINUM_COINS_H

#ifdef CFRU
#define MAX_COINS 999999999
typedef u32 CoinBalance;
u32 Cfru_GameCornerStart(u16 *coins);
u32 Cfru_GameCornerWallet(u16 *coins);
void Cfru_GameCornerSettle(u16 *coins, u32 balance);
#else
#define MAX_COINS 50000
typedef u16 CoinBalance;
#endif

/*
 * Initialize the player's coin case
 *
 * @param coins:    Pointer to coin case amount
 */
void Coins_Init(u16 *coins);

/*
 * Sets the amount of coins in the player's coin case
 *
 * @param coins:    Pointer to coin case amount
 * @param value:    Value to set
 */
void Coins_SetValue(u16 *coins, u32 value);

/*
 * Gets the amount of coins owned
 *
 * @param coins:    Pointer to coin case amount
 *
 * @returns: The amount of coins owned
 */
CoinBalance Coins_GetValue(u16 *coins);

/*
 * Adds an amount of coins. It will fail if the
 * coin case would overflow.
 *
 * @param coins:    Pointer to coin case amount
 * @param amount:   Number of coins to add
 *
 * @returns: TRUE if success, otherwise FALSE
 */
BOOL Coins_Add(u16 *coins, u16 amount);

/*
 * Checks if a certain amount of coins can be
 * added to the coin case without making it overflow.
 *
 * @param coins:    Pointer to coin case amount
 * @param amount:   Number of coins to add
 *
 * @returns: TRUE if success, otherwise FALSE
 */
BOOL Coins_CanAdd(u16 *coins, u16 amount);

/*
 * Subtracts an amount of coins. It will fail if the
 * coin case would overflow.
 *
 * @param coins:    Pointer to coin case amount
 * @param amount:   Number of coins to subtract
 *
 * @returns: TRUE if success, otherwise FALSE
 */
BOOL Coins_Subtract(u16 *coins, u16 amount);

#endif // POKEPLATINUM_COINS_H
