#ifndef IR2AVR_H
#define IR2AVR_H

#include "../utils/common.h"
#include "../IR/label.h"
#include "../IR/IR.h"
#include "../IR/CFG.h"
#include "../IR/liveness_analysis.h"
#include "../AVR/AVR.h"
#include "../C/type.h"

void clashGraph(u64 current_reg, u64Array *regs, u8 *real_reg, u64 reg_number);
u8 load_to_reg(u8 reg, const IRVariable *var, const u8 *real_reg, AVRArray *AVR_instructions);
void IR2AVR(IRArray *ir, AVRArray *AVR_instructions, LabelArray *labels, u64 reg_number);

#endif // IR2AVR_H
