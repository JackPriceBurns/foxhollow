#ifndef GAME_OBJECTS_OBJECT_CLASS_H_
#define GAME_OBJECTS_OBJECT_CLASS_H_

/* loadCharacter copies the class from ObjDef.category to ObjAnimComponent.classId. */
enum ObjectClassId {
    OBJECT_CLASS_PLAYER = 1, /* Sabre and Krystal */
    OBJECT_CLASS_TRICKY = 2,
    OBJECT_CLASS_KRAZOA_SHRINE = 0xB,
    OBJECT_CLASS_SEQUENCE = 0x10,
};

#endif /* GAME_OBJECTS_OBJECT_CLASS_H_ */
