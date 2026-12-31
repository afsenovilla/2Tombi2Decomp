#ifndef ACTOR_H
#define ACTOR_H

#include "common.h"

/* The actor record: everything that lives in the game world (NPCs, enemies, pickups, doors, effects) and Tomba.
 * 0xC0 bytes, then the pointers to its model parts. f_InitializeActorPools builds five pools of 0x34, 0x3A, 0x2A, 0x28
 * and 5 records and f_AllocateActor takes one; f_DestroyActor gives it back. Each actor has a per-frame routine
 * (callback) that is a state machine: `switch (actor->state)`, then on subState / subtype / step.
 *
 * The names come from the research Ghidra database (Tramontane, RiSNFoX and team), Tomba2Edit's actor notes
 * (docs/TOMBA2EDIT.md) and a census of the matched C; unkXX is not known. Handlers reuse fields for their own data, so
 * a name is the common meaning, not a rule. The type is the one most of the code uses; code that reads a field with
 * another type says so with AS_U16(actor->x) etc. */

typedef struct Actor {
    /* 0x00 */ u8 flags;                  /* bit 0: in use (list walkers); an NPC sets 9 at init */
    /* 0x01 */ u8 active;                 /* visible and interactive this frame */
    /* 0x02 */ u8 variant;                /* constructor variant (f_AllocateActor) */
    /* 0x03 */ u8 subtype;                /* which of a handler's kinds this one is; the second switch of many state machines */
    /* 0x04 */ u8 state;                  /* the state machines' switch: 0 init, 1 run, 2 leaving, 3 destroy (f_DestroyActor) */
    /* 0x05 */ u8 subState;
    /* 0x06 */ u8 step;                   /* step within subState */
    /* 0x07 */ u8 subStep;                /* step within step */
    /* 0x08 */ u8 partFrame;
    /* 0x09 */ u8 partCount;
    /* 0x0A */ u8 unk0A;
    /* 0x0B */ u8 renderKind;             /* which draw queue / renderer takes it */
    /* 0x0C */ u8 allocClass;             /* 6: transient effect */
    /* 0x0D */ u8 renderMode;             /* bit 1: use the tint (f_SetActorRenderTint) */
    /* 0x0E */ s16 unk0E;                 /* a persistent bit index in pickups */
    /* 0x10 */ struct Actor *linked;      /* the actor this one works with; for Tomba, what is held or used */
    /* 0x14 */ u8 *unk14;                 /* a second linked actor or a table, by handler */
    /* 0x18 */ u8 tintR;
    /* 0x19 */ u8 tintG;
    /* 0x1A */ u8 tintB;
    /* 0x1B */ u8 tintCode;               /* the primitive code byte that goes with the tint */
    /* 0x1C */ void *callback;            /* the per-frame routine */
    /* 0x20 */ struct Actor *prev;        /* list links */
    /* 0x24 */ struct Actor *next;
    /* 0x28 */ u8 poolFlags;              /* low bits: the pool; 0x80: belongs to an interior */
    /* 0x29 */ u8 onGround;
    /* 0x2A */ u8 zone;                   /* the track segment / location the actor is in */
    /* 0x2B */ u8 hitAngle;               /* direction of the last hit (angle >> 4); cleared every frame */
    /* 0x2C */ u16 xFrac;                 /* position, 16.16 fixed point: POS_X(actor) is the whole word, x its integer part */
    /* 0x2E */ s16 x;
    /* 0x30 */ u16 yFrac;
    /* 0x32 */ s16 y;                     /* negative is up */
    /* 0x34 */ u16 zFrac;
    /* 0x36 */ s16 z;
    /* 0x38 */ u8 *sequence;              /* current animation frame list */
    /* 0x3C */ void *resource;            /* the actor's file (model or sprite bank) */
    /* 0x40 */ s16 timer;
    /* 0x42 */ s16 timer2;
    /* 0x44 */ s16 speed;
    /* 0x46 */ u8 animation;              /* f_SetActorAnimation */
    /* 0x47 */ u8 unk47;
    /* 0x48 */ s16 velX;
    /* 0x4A */ s16 velY;
    /* 0x4C */ s16 velZ;
    /* 0x4E */ s16 unk4E;
    /* 0x50 */ s16 unk50;
    /* 0x52 */ s16 unk52;
    /* 0x54 */ s16 rotX;                  /* rotation, 0x1000 = a full turn */
    /* 0x56 */ s16 rotY;                  /* yaw */
    /* 0x58 */ s16 rotZ;
    /* 0x5A */ s16 unk5A;
    /* 0x5C */ s16 spriteClut;            /* f_DrawActorSpriteParts: the palette of every piece when not zero */
    /* 0x5E */ u8 behaviour;              /* pickup or contact behaviour, by handler */
    /* 0x5F */ u8 contactSide;            /* side of the last contact: 2 or 3, 0 when there is none */
    /* 0x60 */ s16 unk60;                 /* 0x60..0x6E: the handler's own data */
    /* 0x62 */ s16 unk62;
    /* 0x64 */ s16 unk64;
    /* 0x66 */ s16 unk66;
    /* 0x68 */ s16 unk68;                 /* the item id in pickups */
    /* 0x6A */ s16 unk6A;                 /* the interior id in pickups */
    /* 0x6C */ s16 unk6C;
    /* 0x6E */ s16 unk6E;
    /* 0x70 */ u8 scriptStatus;           /* 1 running, 2 loaded, 0xFF finished */
    /* 0x71 */ u8 scriptFlags;
    /* 0x72 */ s16 scriptCommand;         /* the script command being run and its two arguments */
    /* 0x74 */ s16 scriptArg1;
    /* 0x76 */ s16 scriptArg2;
    /* 0x78 */ u8 interaction;
    /* 0x79 */ u8 animationDone;          /* cleared by f_SetActorAnimation */
    /* 0x7A */ u8 dialogue;               /* dialogue selector of NPCs */
    /* 0x7B */ u8 restAnimation;
    /* 0x7C */ s16 unk7C;                 /* a pointer to the animation table in scripted actors */
    /* 0x7E */ s16 unk7E;
    /* 0x80 */ s16 radius;                /* collision cylinder */
    /* 0x82 */ s16 width;
    /* 0x84 */ s16 heightOffset;
    /* 0x86 */ s16 height;
    /* 0x88 */ s16 unk88;
    /* 0x8A */ s16 unk8A;
    /* 0x8C */ s16 unk8C;
    /* 0x8E */ s16 unk8E;
    /* 0x90 */ s16 unk90;
    /* 0x92 */ s16 unk92;
    /* 0x94 */ s16 unk94;
    /* 0x96 */ s16 unk96;
    /* 0x98 */ s16 matrix[9];             /* root rotation matrix and translation */
    /* 0xAA */ s16 unkAA;
    /* 0xAC */ s32 matrixT[3];
    /* 0xB8 */ s16 scaleX;                /* 0x1000 = 1.0 */
    /* 0xBA */ s16 scaleY;
    /* 0xBC */ s16 scaleZ;
    /* 0xBE */ u8 mirrored;               /* also a free byte in many handlers */
    /* 0xBF */ u8 unkBF;
    /* 0xC0 */ u8 *parts[32];             /* the model parts */
} Actor; /* 0x140 */

/* Tomba's own record (g_Tomba, 0x800E7E80): an actor with more fields after the parts. */
typedef struct Tomba {
    /* 0x00 */ u8 flags;                  /* bit 0: in use (list walkers); an NPC sets 9 at init */
    /* 0x01 */ u8 active;                 /* visible and interactive this frame */
    /* 0x02 */ u8 variant;                /* constructor variant (f_AllocateActor) */
    /* 0x03 */ u8 subtype;                /* which of a handler's kinds this one is; the second switch of many state machines */
    /* 0x04 */ u8 state;                  /* the state machines' switch: 0 init, 1 run, 2 leaving, 3 destroy (f_DestroyActor) */
    /* 0x05 */ u8 subState;
    /* 0x06 */ u8 step;                   /* step within subState */
    /* 0x07 */ u8 subStep;                /* step within step */
    /* 0x08 */ u8 partFrame;
    /* 0x09 */ u8 partCount;
    /* 0x0A */ u8 unk0A;
    /* 0x0B */ u8 renderKind;             /* which draw queue / renderer takes it */
    /* 0x0C */ u8 allocClass;             /* 6: transient effect */
    /* 0x0D */ u8 renderMode;             /* bit 1: use the tint (f_SetActorRenderTint) */
    /* 0x0E */ s16 unk0E;                 /* a persistent bit index in pickups */
    /* 0x10 */ struct Actor *linked;      /* the actor this one works with; for Tomba, what is held or used */
    /* 0x14 */ u8 *unk14;                 /* a second linked actor or a table, by handler */
    /* 0x18 */ u8 tintR;
    /* 0x19 */ u8 tintG;
    /* 0x1A */ u8 tintB;
    /* 0x1B */ u8 tintCode;               /* the primitive code byte that goes with the tint */
    /* 0x1C */ void *callback;            /* the per-frame routine */
    /* 0x20 */ struct Actor *prev;        /* list links */
    /* 0x24 */ struct Actor *next;
    /* 0x28 */ u8 poolFlags;              /* low bits: the pool; 0x80: belongs to an interior */
    /* 0x29 */ u8 onGround;
    /* 0x2A */ u8 zone;                   /* the track segment / location the actor is in */
    /* 0x2B */ u8 hitAngle;               /* direction of the last hit (angle >> 4); cleared every frame */
    /* 0x2C */ u16 xFrac;                 /* position, 16.16 fixed point: POS_X(actor) is the whole word, x its integer part */
    /* 0x2E */ s16 x;
    /* 0x30 */ u16 yFrac;
    /* 0x32 */ s16 y;                     /* negative is up */
    /* 0x34 */ u16 zFrac;
    /* 0x36 */ s16 z;
    /* 0x38 */ u8 *sequence;              /* current animation frame list */
    /* 0x3C */ void *resource;            /* the actor's file (model or sprite bank) */
    /* 0x40 */ s16 timer;
    /* 0x42 */ s16 timer2;
    /* 0x44 */ s16 speed;
    /* 0x46 */ u8 animation;              /* f_SetActorAnimation */
    /* 0x47 */ u8 unk47;
    /* 0x48 */ s16 velX;
    /* 0x4A */ s16 velY;
    /* 0x4C */ s16 velZ;
    /* 0x4E */ s16 unk4E;
    /* 0x50 */ s16 unk50;
    /* 0x52 */ s16 unk52;
    /* 0x54 */ s16 rotX;                  /* rotation, 0x1000 = a full turn */
    /* 0x56 */ s16 rotY;                  /* yaw */
    /* 0x58 */ s16 rotZ;
    /* 0x5A */ s16 unk5A;
    /* 0x5C */ s16 spriteClut;            /* f_DrawActorSpriteParts: the palette of every piece when not zero */
    /* 0x5E */ u8 behaviour;              /* pickup or contact behaviour, by handler */
    /* 0x5F */ u8 contactSide;            /* side of the last contact: 2 or 3, 0 when there is none */
    /* 0x60 */ u8 unk60;
    /* 0x61 */ u8 unk61;
    /* 0x62 */ s16 bodyHeight;
    /* 0x64 */ s16 unk64;
    /* 0x66 */ s16 unk66;
    /* 0x68 */ s16 unk68;
    /* 0x6A */ s16 groundFlags;           /* flags of the terrain underfoot (g_GroundFlags) */
    /* 0x6C */ u8 weapon;                 /* equipment, item ids */
    /* 0x6D */ u8 pants;
    /* 0x6E */ u8 back;
    /* 0x6F */ u8 clothes;
    /* 0x70 */ u8 scriptStatus;           /* 1 running, 2 loaded, 0xFF finished */
    /* 0x71 */ u8 scriptFlags;
    /* 0x72 */ s16 scriptCommand;         /* the script command being run and its two arguments */
    /* 0x74 */ s16 scriptArg1;
    /* 0x76 */ s16 scriptArg2;
    /* 0x78 */ u8 interaction;
    /* 0x79 */ u8 animationDone;          /* cleared by f_SetActorAnimation */
    /* 0x7A */ u8 dialogue;               /* dialogue selector of NPCs */
    /* 0x7B */ u8 restAnimation;
    /* 0x7C */ s16 unk7C;                 /* a pointer to the animation table in scripted actors */
    /* 0x7E */ s16 unk7E;
    /* 0x80 */ s16 radius;                /* collision cylinder */
    /* 0x82 */ s16 width;
    /* 0x84 */ s16 heightOffset;
    /* 0x86 */ s16 height;
    /* 0x88 */ s16 unk88;
    /* 0x8A */ s16 unk8A;
    /* 0x8C */ s16 unk8C;
    /* 0x8E */ s16 unk8E;
    /* 0x90 */ s16 unk90;
    /* 0x92 */ s16 unk92;
    /* 0x94 */ s16 unk94;
    /* 0x96 */ s16 unk96;
    /* 0x98 */ s16 matrix[9];             /* root rotation matrix and translation */
    /* 0xAA */ s16 unkAA;
    /* 0xAC */ s32 matrixT[3];
    /* 0xB8 */ s16 scaleX;                /* 0x1000 = 1.0 */
    /* 0xBA */ s16 scaleY;
    /* 0xBC */ s16 scaleZ;
    /* 0xBE */ u8 mirrored;               /* also a free byte in many handlers */
    /* 0xBF */ u8 unkBF;
    /* 0xC0 */ u8 *parts[32];             /* the model parts */
    /* 0x140 */ s16 planeYaw;             /* direction of the track Tomba moves along */
    /* 0x142 */ s16 targetYaw;
    /* 0x144 */ u8 unk144;
    /* 0x145 */ u8 airState;              /* 0 on the ground, 1 going up, 2 falling */
    /* 0x146 */ u8 supportState;          /* not zero while attached to a support */
    /* 0x147 */ u8 facing;                /* 0 or 1: side Tomba looks to */
    /* 0x148 */ u8 unk148;
    /* 0x149 */ u8 moveSide;              /* bit 0: side of the movement; bit 1: standing; 4 in a skid */
    /* 0x14A */ u8 directionInput;        /* bit 0: side; bit 1: neither side held; 4: up, 8: down */
    /* 0x14B */ u8 unk14B;
    /* 0x14C */ s16 supportX;             /* the point tested against supports */
    /* 0x14E */ s16 supportY;
    /* 0x150 */ s16 supportZ;
    /* 0x152 */ s16 supportDistance;
    /* 0x154 */ s16 supportTurnSpeed;
    /* 0x156 */ s16 supportOffsetY;
    /* 0x158 */ u8 *supportTarget;        /* the support Tomba is attached to */
    /* 0x15C */ u8 unk15C;
    /* 0x15D */ u8 unk15D;
    /* 0x15E */ s16 targetSpeed;
    /* 0x160 */ u8 unk160;
    /* 0x161 */ u8 unk161;
    /* 0x162 */ u8 unk162;
    /* 0x163 */ u8 unk163;
    /* 0x164 */ u8 supportKind;
    /* 0x165 */ u8 dashing;
    /* 0x166 */ u8 supportMotionFlags;
    /* 0x167 */ u8 motionState;
    /* 0x168 */ u8 supportMotionLevel;
    /* 0x169 */ u8 supportInput;
    /* 0x16A */ u8 contactAction;
    /* 0x16B */ u8 forcedOrientation;     /* not zero: the movement plane is not taken from the terrain */
    /* 0x16C */ s16 unk16C;
    /* 0x16E */ s16 health;
    /* 0x170 */ s16 shownHealth;          /* a difference with health starts the damage reaction */
    /* 0x172 */ s16 recoveryTimer;        /* cannot be hit while it runs */
    /* 0x174 */ u8 statusFlags;           /* 1 laughing, 2 crying, 4 small, 0x10 / 0x20 always running */
    /* 0x175 */ u8 unk175;
    /* 0x176 */ u8 unk176;
    /* 0x177 */ u8 unk177;
    /* 0x178 */ u8 airFrames;
    /* 0x179 */ u8 birdClothesState;
    /* 0x17A */ u8 itemLock;
    /* 0x17B */ u8 forceUpdate;
    /* 0x17C */ u8 areaActionEnabled;
    /* 0x17D */ u8 unk17D;
    /* 0x17E */ u16 appearanceFlags;      /* what the clothes change in looks and physics; 0x8000: small */
    /* 0x180 */ u8 unk180;
    /* 0x181 */ u8 swimming;
    /* 0x182 */ s16 unk182;
} Tomba; /* 0x184 */

/* A field read or written with another type than its own. */
#define AS_S8(field) (*(s8 *)&(field))
#define AS_U8(field) (*(u8 *)&(field))
#define AS_S16(field) (*(s16 *)&(field))
#define AS_U16(field) (*(u16 *)&(field))
#define AS_S32(field) (*(s32 *)&(field))
#define AS_U32(field) (*(u32 *)&(field))
#define AS_PTR(field) (*(u8 **)&(field))
#define AS_VOIDP(field) (*(void **)&(field))

/* The position as 16.16 fixed point, and its address (three words: x, y, z). */
#define POS_X(a) AS_S32((a)->xFrac)
#define POS_Y(a) AS_S32((a)->yFrac)
#define POS_Z(a) AS_S32((a)->zFrac)
#define POS(a) ((u8 *)&(a)->xFrac)

#endif
