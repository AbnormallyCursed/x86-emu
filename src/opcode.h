#ifndef OPCODE_H
#define OPCODE_H

void opcode_decode_single(struct core64* ctx);
void opcode_decode_double(struct core64* ctx);
void opcode_decode_triple(struct core64* ctx);

#endif