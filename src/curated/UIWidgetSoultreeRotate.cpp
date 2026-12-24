/* UIWidgetSoultreeRotate - 4 funcs (soultree-rotate UI widget)
 * mem-tags: 0x42dff0/0x42e000/0x42e010/0x42e030 (widget settings)
 * helpers: FUN_00105b30/00105c10 (PhysicsResponse base), FUN_001421b0
 *     (widget-load), FUN_00103e70 free
 * vtable: 0x458d70
 */

/* 00234ed0 (120B) ctor (FUN-00105b30 base, arg-3; vtable 0x458d70 at obj+8;
     obj+0x30 = p2; obj +0x34-0x60 = 0) */
UIWidgetSoultreeRotate::UIWidgetSoultreeRotate(u64 self, u32 p2, u64 p3) { }
/* 00234f50 (96B) dtor (vtable; FUN_00105c10 base; free-arg) */
long UIWidgetSoultreeRotate::UIWidgetSoultreeRotateDelThis(short free) { }
/* 00234fb0 (160B) LoadSettings (fun-001421b0 tags into +0x3c/+0x40/+0x44/+0x48;
     obj+0x34 = p2) */
UIWidgetSoultreeRotate::Load(u32 p2, u64 p3) { }
/* 00235050 (116B) Fetch (obj+0x38 = 1; if +0x3c or +0x40 zero: if +0x3c: vptr+
     0x24; if +0x40: vptr+0x1c; toggle-visibility (XOR of the two)) */
void UIWidgetSoultreeRotate::Fetch(u64 self) { }
