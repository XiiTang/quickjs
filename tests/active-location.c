// Compile this translation unit instead of quickjs.c to exercise private frame boundaries.
#include "../quickjs.c"
#include <assert.h>

int main(void)
{
    JSRuntime *rt = JS_NewRuntime();
    JSContext *ctx = JS_NewContext(rt);
    JSAtom target = JS_NewAtom(ctx, "program.js");
    JSAtom other = JS_NewAtom(ctx, "program.js.extra");
    uint8_t code[4] = {0};
    /* A mapping at offset 0 for 3:7, one at offset 2 for 4:8. */
    uint8_t table[] = {0, 0, 4, 12, 0, 2, 2, 2};
    JSFunctionBytecode b = {0}, outer = {0};
    JSObject fn = {0}, caller = {0}, native = {0};
    JSStackFrame frames[11] = {0};
    int line, col, i;
    b.filename = target;
    b.line_num = b.col_num = 1;
    b.byte_code_buf = code + 1;
    b.byte_code_len = 3;
    b.pc2line_buf = table;
    b.pc2line_len = sizeof(table);
    outer = b;
    fn.class_id = caller.class_id = JS_CLASS_BYTECODE_FUNCTION;
    fn.u.func.function_bytecode = &b;
    caller.u.func.function_bytecode = &outer;
    native.class_id = JS_CLASS_C_FUNCTION;
    for (i = 0; i < 10; i++) {
        frames[i].cur_func = JS_MKPTR(JS_TAG_OBJECT, &native);
        frames[i].prev_frame = &frames[i + 1];
    }
    rt->current_stack_frame = frames;
#define READ() JS_GetActiveLocation(ctx, target, 10, &line, &col)
    assert(!READ());
    frames[10].cur_func = JS_MKPTR(JS_TAG_OBJECT, &caller);
    frames[10].cur_pc = code + 2;
    assert(!READ());
    frames[9].cur_func = JS_MKPTR(JS_TAG_OBJECT, &caller);
    frames[9].cur_pc = code + 2;
    assert(READ() && line == 3 && col == 7);
    frames[8].cur_func = JS_MKPTR(JS_TAG_OBJECT, &fn);
    frames[8].cur_pc = code + 4;
    assert(READ() && line == 4 && col == 8);
    frames[8].location_unknown = true;
    assert(!READ()); /* a previous PC and an outer mapping are both valid */
    frames[8].location_unknown = false;
    frames[8].cur_pc = code + 2;
    table[1] = 1; /* first mapping starts after the queried offset */
    assert(!READ());
    table[1] = 0;
    frames[8].cur_pc = code + 4;
    b.backtrace_barrier = true;
    assert(READ() && line == 4);
    b.filename = other;
    assert(!READ());
    b.backtrace_barrier = false;
    assert(READ() && line == 3);
    b.filename = target;
    frames[8].cur_pc = NULL;
    assert(!READ());
    frames[8].cur_pc = code;
    assert(!READ());
    frames[8].cur_pc = code + 1;
    assert(!READ());
    frames[8].cur_pc = code + 4;
    b.byte_code_len = 2;
    assert(!READ());
    b.byte_code_len = 3;
    b.pc2line_len = 0;
    assert(!READ());
    b.pc2line_len = 5; // truncated after first entry
    assert(!READ());
    b.pc2line_buf = NULL;
    assert(!READ());
    rt->current_stack_frame = NULL;
    assert(!READ());
    JS_FreeAtom(ctx, target);
    JS_FreeAtom(ctx, other);
    JS_FreeContext(ctx);
    JS_FreeRuntime(rt);
    return 0;
}
