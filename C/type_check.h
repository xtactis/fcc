/* date = May 13th 2021 3:07 pm */

#ifndef TYPE_CHECK_H
#define TYPE_CHECK_H

#include "../utils/common.h"
#include "symbol_table.h"
#include "token.h"
#include "type.h"
#include "node.h"

#define internal_error internal_error(__FILE__, __LINE__)

static inline Type *type_of(Node *AST) {
    return AST->type;
}

bool is_pointer(Type *type);
bool is_void_pointer(Type *type);
void do_deref(Type *type);
bool is_array(Type *type);
bool is_struct(Type *type);
bool is_function(Type *type);
bool is_union(Type *type);
Type *get_base_type(Type *type);
bool is_scalar(Type *type);
bool is_integer(Type *type);
bool is_lvalue(Node *node); // NOTE(mdizdar): should be good?
bool is_signed(Type *type);
bool is_void(Type *type);

typedef enum Signedness {
    NA = 0,
    SIGNED = 1,
    UNSIGNED = 2,
} Signedness;

Signedness signedness(Type *type);
bool types_are_equal_or_coercible(Type *t1, Type *t2);
Type *coerce(Type *t1, Type *t2);
void type_check_params(Node *AST, Declaration *params, u64 param_count);
u64 type_check(Node *AST, Type *return_type);

#endif //TYPE_CHECK_H
