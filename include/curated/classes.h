/* classes.h - the classes of the characters, for the end of a unit which defines the destructor of one of them. From
 * the class the compiler makes its vtables, its type information and, for each virtual function which the vtable of the
 * virtual base GameObject reaches, the thunk that takes `this` back to the whole object. The functions themselves are
 * those of the C sources: a member Class::Name is the function Class_Name (tools/cxx_names.py).
 */
#ifndef CURATED_CLASSES_H
#define CURATED_CLASSES_H

#undef BaseObject
#undef GameObject
#undef Character
#undef CollisionCharacter
#undef QuadzillaRider
#undef QuadzillaFirstPersonArm
#undef QuadzillaFirstPersonLeftArm
#undef QuadzillaFirstPersonRightArm

class BaseObject {
    s64 refCount;                               /* +0x00 */
public:                                         /* +0x08 the vtable */
    virtual ~BaseObject();
    virtual s64  AddRef();
    virtual s32  Release();
    virtual s64  RefCount();
};

class GameObject : public BaseObject {          /* 0x30 B; the same fields as in curated/game_object.h */
    u32 fields[8];                              /* +0x10 */
public:
    virtual ~GameObject();
    virtual s32  Release();
    virtual void Deactivate();
    virtual void DeactivateTree();
    virtual void Activate();
    virtual void ActivateTree();
    virtual void OnDeactivate();
    virtual void OnActivate();
    virtual GameObject *Self();
    virtual int  TickInactive(float dt);
    virtual int  Tick(float dt);
    virtual int  Slot13();
    virtual int  PrepareGeom();
    virtual int  RenderPre3D();
    virtual int  Render3D();
    virtual int  RenderPost3D();
    virtual int  Pause(int paused);
    virtual int  LostFocus();
    virtual int  Restore();
    virtual int  HandleEvent(int event);
    virtual int  KeyUp(int a, int b);
    virtual int  KeyDown(int a, int b);
    virtual int  HandlePacket(int a, int b, int c, int d, int e);
    virtual void Kill();
    virtual void DumpHierarchy(const char *indent, unsigned int a, int b);
};

class Character : public virtual GameObject {
    u8 fields[0x22c];                           /* +0x004 */
public:                                         /* +0x230 the vtable */
    virtual ~Character();
};

#endif
