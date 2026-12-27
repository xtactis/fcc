/* date = May 12th 2021 6:42 am */
#ifndef IR_GEN_H
#define IR_GEN_H

#include <stdlib.h>

#include "../utils/common.h"
#include "symbol_table.h"
#include "token.h"
#include "type.h"
#include "arena.h"
#include "node.h"

#include "../IR/IR.h"
#include "../IR/IRPointer.h"

extern TemporaryID temporary_index;
extern LabelID label_index;

#define ADD_PHI(...) NOT_IMPL;

typedef SymbolTableEntryPtr STEPtr;
typedef TemporaryID TempID;

static inline u64 STEPtr_hash(const STEPtr *key) {
    return u64_hash((const u64 *)key);
}

static inline void STEPtr_copy(STEPtr *dest, const STEPtr *src) {
    *dest = *src;
}

static inline bool STEPtr_eq(const STEPtr *a, const STEPtr *b) {
    return *a == *b;
}

static inline void STEPtr_print(const STEPtr *p) {
    printf("%p", p);
}

static inline void TempID_copy(TempID *dest, const TempID *src) {
    *dest = *src;
}

static inline bool TempID_eq(const TempID *a, const TempID *b) {
    return *a == *b;
}

static inline u64 TempID_hash(const TempID *a) {
    return u64_hash(a);
}

static inline void TempID_print(const TempID *a) {
    printf("%lu", *a);
}

_generate_hash_map_header(STEPtr, TempID);
_generate_hash_map_header(TempID, TempID);

typedef struct IRContext {
    u64 loop_top;
    u64 loop_end;
    u64 loop_continue;

    u64 declaration_relative_address;
    
    bool in_loop;
    bool global;
    bool lhs;
} IRContext;

static inline bool Token_is_value(Token *token) {
    return token->type == TOKEN_IDENT || (token->type >= TOKEN_LITERAL && token->type < TOKEN_KEYWORD);
}

static inline Op Token_comp_assign_to_Op(TokenType type) {
    switch ((int)type) {
        case TOKEN_ADD_ASSIGN: case TOKEN_PREINC: case TOKEN_POSTINC: return (Op)'+';
        case TOKEN_SUB_ASSIGN: case TOKEN_PREDEC: case TOKEN_POSTDEC: return (Op)'-';
        case TOKEN_MUL_ASSIGN:    return (Op)'*';
        case TOKEN_DIV_ASSIGN:    return (Op)'/';
        case TOKEN_MOD_ASSIGN:    return (Op)'%';
        case TOKEN_OR_ASSIGN:     return (Op)'|';
        case TOKEN_AND_ASSIGN:    return (Op)'&';
        case TOKEN_XOR_ASSIGN:    return (Op)'^';
        case TOKEN_BITNOT_ASSIGN: return (Op)'~';
        case TOKEN_BIT_L_ASSIGN:  return OP_BITSHIFT_LEFT;
        case TOKEN_BIT_R_ASSIGN:  return OP_BITSHIFT_RIGHT;
        default: error(0, "look at dis dood (%llu)", type);
    }
}

static inline Op Token_unary_to_Op(TokenType type) {
    switch ((int)type) {
        case TOKEN_DEREF:   return OP_DEREF;
        case TOKEN_ADDRESS: return OP_ADDRESS;
        case '~':           return (Op)'~';
        case '!':           return (Op)'!';
        case TOKEN_PLUS:    return OP_PLUS;
        case TOKEN_MINUS:   return OP_MINUS;
        default: error(0, "look at dis dood (%llu)", type);
    }
}

u64 add_specific_label(IRArray *generated_IR, u64 index);
u64 add_label(IRArray *generated_IR);
void add_named_label(IRArray *generated_IR, String *label_name);
IR move_to_temp(IRVariable x);
OperandType operand_from_type(Type *type); // I'm just gonna pretend structs don't exist
void find_changed_variables(u64 start_index, u64 end_index, const Scope *current_scope, const IRArray *generated_IR, STEPtrTempIDHashMap *changed_vars);
TemporaryID get_id_before(const LineTemporaryIDArray *all_ids, Line line);
IRVariable IR_generate(Node *AST, IRArray *generated_IR, const Scope *current_scope, IRContext *context);

#endif //IR_GEN_H
