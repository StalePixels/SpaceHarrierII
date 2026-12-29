#ifndef BANK_H
#define BANK_H

/* WORKAROUND(z88dk bank-array-integer-range): the plain forms are
 *     static type name[size];
 *     static const type name[] = { ... };
 * An array in a bank makes z80asm warn "integer range" where the code takes the high byte
 * of its address. Through a pointer it does not. Use it outside functions, as
 * WORKAROUND(z88dk bank-static-local-init): a static with a start value in a function of a
 * bank is 0 there. */
#define BANK_ARRAY(type, name, size) \
    static type name##_room[size]; \
    static type *name = name##_room

#endif
