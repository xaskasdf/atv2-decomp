/* class_fields.h - to be included before every other header, in a unit which ends with curated/classes.h: the
 * structures with the objects' fields give up the classes' names, so that the classes can have them. */
#ifndef CURATED_CLASS_FIELDS_H
#define CURATED_CLASS_FIELDS_H

#define BaseObject                      BaseObjectFields
#define GameObject                      GameObjectFields
#define Character                       CharacterFields
#define CollisionCharacter              CollisionCharacterFields
#define QuadzillaRider                  QuadzillaRiderFields
#define QuadzillaFirstPersonArm         QuadzillaFirstPersonArmFields
#define QuadzillaFirstPersonLeftArm     QuadzillaFirstPersonLeftArmFields
#define QuadzillaFirstPersonRightArm    QuadzillaFirstPersonRightArmFields

#endif
