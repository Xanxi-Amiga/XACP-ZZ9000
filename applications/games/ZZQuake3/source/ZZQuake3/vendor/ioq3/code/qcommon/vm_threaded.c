/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Quake III Arena source code; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/
/* A7: mechanically derived from the bundled vm_interpreted.c, same GPL. */
#include "vm_local.h"
#include "wire.h"
#include "port.h"
int	VM_CallThreaded( vm_t *vm, int *args ) {
	byte		stack[OPSTACK_SIZE + 15];
	int		*opStack;
	uint8_t 	opStackOfs;
	int		programCounter;
	int		programStack;
	int		stackOnEntry;
	byte	*image;
	int		*codeImage;
	int		v1;
	int		dataMask;
	int		arg;
    unsigned vmprof=port_option(OPTIONS)&(OPT_VMPROFILE|OPT_PROFILE);
    unsigned vmstamp=vmprof?zzq_us_now():0;
    unsigned opcode;

	// interpret the code
	vm->currentlyInterpreting = qtrue;

	// we might be called recursively, so this might not be the very top
	programStack = stackOnEntry = vm->programStack;

	// set up the stack frame 

	image = vm->dataBase;
	codeImage = (int *)vm->codeBase;
	dataMask = vm->dataMask;
	
	programCounter = 0;

	programStack -= ( 8 + 4 * MAX_VMMAIN_ARGS );

	for ( arg = 0; arg < MAX_VMMAIN_ARGS; arg++ )
		*(int *)&image[ programStack + 8 + arg * 4 ] = args[ arg ];

	*(int *)&image[ programStack + 4 ] = 0;	// return stack
	*(int *)&image[ programStack ] = -1;	// will terminate the loop on return

	VM_Debug(0);

	// leave a free spot at start of stack so
	// that as long as opStack is valid, opStack-1 will
	// not corrupt anything
	opStack = PADP(stack, 16);
	*opStack = 0xDEADBEEF;
	opStackOfs = 0;

//	vm_debugLevel=2;
	// main interpreter loop, will exit when a LEAVE instruction
	// grabs the -1 program counter

#define r2 codeImage[programCounter]

	while ( 1 ) {
		int r0, r1;
//		unsigned int	r2;

        /* Direct-threaded dispatch: same expanded bytecode and opcode bodies.
           Bounds-check dispatch before jumping, including malformed opcodes. */
        static void *const targets[OP_CVFI+1] = {
            [OP_IGNORE]=&&L_OP_IGNORE,
            [OP_BREAK]=&&L_OP_BREAK,
            [OP_CONST]=&&L_OP_CONST,
            [OP_LOCAL]=&&L_OP_LOCAL,
            [OP_LOAD4]=&&L_OP_LOAD4,
            [OP_LOAD2]=&&L_OP_LOAD2,
            [OP_LOAD1]=&&L_OP_LOAD1,
            [OP_STORE4]=&&L_OP_STORE4,
            [OP_STORE2]=&&L_OP_STORE2,
            [OP_STORE1]=&&L_OP_STORE1,
            [OP_ARG]=&&L_OP_ARG,
            [OP_BLOCK_COPY]=&&L_OP_BLOCK_COPY,
            [OP_CALL]=&&L_OP_CALL,
            [OP_PUSH]=&&L_OP_PUSH,
            [OP_POP]=&&L_OP_POP,
            [OP_ENTER]=&&L_OP_ENTER,
            [OP_LEAVE]=&&L_OP_LEAVE,
            [OP_JUMP]=&&L_OP_JUMP,
            [OP_EQ]=&&L_OP_EQ,
            [OP_NE]=&&L_OP_NE,
            [OP_LTI]=&&L_OP_LTI,
            [OP_LEI]=&&L_OP_LEI,
            [OP_GTI]=&&L_OP_GTI,
            [OP_GEI]=&&L_OP_GEI,
            [OP_LTU]=&&L_OP_LTU,
            [OP_LEU]=&&L_OP_LEU,
            [OP_GTU]=&&L_OP_GTU,
            [OP_GEU]=&&L_OP_GEU,
            [OP_EQF]=&&L_OP_EQF,
            [OP_NEF]=&&L_OP_NEF,
            [OP_LTF]=&&L_OP_LTF,
            [OP_LEF]=&&L_OP_LEF,
            [OP_GTF]=&&L_OP_GTF,
            [OP_GEF]=&&L_OP_GEF,
            [OP_NEGI]=&&L_OP_NEGI,
            [OP_ADD]=&&L_OP_ADD,
            [OP_SUB]=&&L_OP_SUB,
            [OP_DIVI]=&&L_OP_DIVI,
            [OP_DIVU]=&&L_OP_DIVU,
            [OP_MODI]=&&L_OP_MODI,
            [OP_MODU]=&&L_OP_MODU,
            [OP_MULI]=&&L_OP_MULI,
            [OP_MULU]=&&L_OP_MULU,
            [OP_BAND]=&&L_OP_BAND,
            [OP_BOR]=&&L_OP_BOR,
            [OP_BXOR]=&&L_OP_BXOR,
            [OP_BCOM]=&&L_OP_BCOM,
            [OP_LSH]=&&L_OP_LSH,
            [OP_RSHI]=&&L_OP_RSHI,
            [OP_RSHU]=&&L_OP_RSHU,
            [OP_NEGF]=&&L_OP_NEGF,
            [OP_ADDF]=&&L_OP_ADDF,
            [OP_SUBF]=&&L_OP_SUBF,
            [OP_DIVF]=&&L_OP_DIVF,
            [OP_MULF]=&&L_OP_MULF,
            [OP_CVIF]=&&L_OP_CVIF,
            [OP_CVFI]=&&L_OP_CVFI,
            [OP_SEX8]=&&L_OP_SEX8,
            [OP_SEX16]=&&L_OP_SEX16,
        };
#define DISPATCH2() do { opcode=(unsigned)codeImage[programCounter++]; \
    if(opcode>OP_CVFI || !targets[opcode]) goto bad_opcode; \
    goto *targets[opcode]; } while(0)
#define DISPATCH() do { r0=opStack[opStackOfs]; \
    r1=opStack[(uint8_t)(opStackOfs-1)]; DISPATCH2(); } while(0)
        DISPATCH();
        L_OP_IGNORE:
            DISPATCH();
		L_OP_BREAK:
			vm->breakCount++;
			DISPATCH2();
		L_OP_CONST:
			opStackOfs++;
			r1 = r0;
			r0 = opStack[opStackOfs] = r2;
			
			programCounter += 1;
			DISPATCH2();
		L_OP_LOCAL:
			opStackOfs++;
			r1 = r0;
			r0 = opStack[opStackOfs] = r2+programStack;

			programCounter += 1;
			DISPATCH2();

		L_OP_LOAD4:
			r0 = opStack[opStackOfs] = *(int *) &image[ r0 & dataMask ];
			DISPATCH2();
		L_OP_LOAD2:
			r0 = opStack[opStackOfs] = *(unsigned short *)&image[ r0 & dataMask ];
			DISPATCH2();
		L_OP_LOAD1:
			r0 = opStack[opStackOfs] = image[ r0 & dataMask ];
			DISPATCH2();

		L_OP_STORE4:
			*(int *)&image[ r1 & dataMask ] = r0;
			opStackOfs -= 2;
			DISPATCH();
		L_OP_STORE2:
			*(short *)&image[ r1 & dataMask ] = r0;
			opStackOfs -= 2;
			DISPATCH();
		L_OP_STORE1:
			image[ r1 & dataMask ] = r0;
			opStackOfs -= 2;
			DISPATCH();

		L_OP_ARG:
			// single byte offset from programStack
			*(int *)&image[ (codeImage[programCounter] + programStack) & dataMask ] = r0;
			opStackOfs--;
			programCounter += 1;
			DISPATCH();

		L_OP_BLOCK_COPY:
			VM_BlockCopy(r1, r0, r2);
			programCounter += 1;
			opStackOfs -= 2;
			DISPATCH();

		L_OP_CALL:
			// save current program counter
			*(int *)&image[ programStack ] = programCounter;
			
			// jump to the location on the stack
			programCounter = r0;
			opStackOfs--;
			if ( programCounter < 0 ) {
				// system call
				int		r;
//				int		temp;
				// save the stack to allow recursive VM entry
//				temp = vm->callLevel;
				vm->programStack = programStack - 4;
				*(int *)&image[ programStack + 4 ] = -1 - programCounter;

//VM_LogSyscalls( (int *)&image[ programStack + 4 ] );
				{
                    if(vmprof) q3_vm_us+=zzq_us_now()-vmstamp;
					// the vm has ints on the stack, we expect
					// pointers so we might have to convert it
					if (sizeof(intptr_t) != sizeof(int)) {
						intptr_t argarr[ MAX_VMSYSCALL_ARGS ];
						int *imagePtr = (int *)&image[ programStack ];
						int i;
						for (i = 0; i < ARRAY_LEN(argarr); ++i) {
							argarr[i] = *(++imagePtr);
						}
						r = vm->systemCall( argarr );
					} else {
						intptr_t* argptr = (intptr_t *)&image[ programStack + 4 ];
						r = vm->systemCall( argptr );
					}
                    if(vmprof) vmstamp=zzq_us_now();
				}


				// save return value
				opStackOfs++;
				opStack[opStackOfs] = r;
				programCounter = *(int *)&image[ programStack ];
//				vm->callLevel = temp;
			} else if ( (unsigned)programCounter >= vm->instructionCount ) {
				Com_Error( ERR_DROP, "VM program counter out of range in OP_CALL" );
				return 0;
			} else {
				programCounter = vm->instructionPointers[ programCounter ];
			}
			DISPATCH();

		// push and pop are only needed for discarded or bad function return values
		L_OP_PUSH:
			opStackOfs++;
			DISPATCH();
		L_OP_POP:
			opStackOfs--;
			DISPATCH();

		L_OP_ENTER:
			// get size of stack frame
			v1 = r2;

			programCounter += 1;
			programStack -= v1;
			DISPATCH();
		L_OP_LEAVE:
			// remove our stack frame
			v1 = r2;

			programStack += v1;

			// grab the saved program counter
			programCounter = *(int *)&image[ programStack ];
			// check for leaving the VM
			if ( programCounter == -1 ) {
				goto done;
			} else if ( (unsigned)programCounter >= vm->codeLength ) {
				Com_Error( ERR_DROP, "VM program counter out of range in OP_LEAVE" );
				return 0;
			}
			DISPATCH();

		/*
		===================================================================
		BRANCHES
		===================================================================
		*/

		L_OP_JUMP:
			if ( (unsigned)r0 >= vm->instructionCount )
			{
				Com_Error( ERR_DROP, "VM program counter out of range in OP_JUMP" );
				return 0;
			}

			programCounter = vm->instructionPointers[ r0 ];

			opStackOfs--;
			DISPATCH();

		L_OP_EQ:
			opStackOfs -= 2;
			if ( r1 == r0 ) {
				programCounter = r2;	//vm->instructionPointers[r2];
				DISPATCH();
			} else {
				programCounter += 1;
				DISPATCH();
			}

		L_OP_NE:
			opStackOfs -= 2;
			if ( r1 != r0 ) {
				programCounter = r2;	//vm->instructionPointers[r2];
				DISPATCH();
			} else {
				programCounter += 1;
				DISPATCH();
			}

		L_OP_LTI:
			opStackOfs -= 2;
			if ( r1 < r0 ) {
				programCounter = r2;	//vm->instructionPointers[r2];
				DISPATCH();
			} else {
				programCounter += 1;
				DISPATCH();
			}

		L_OP_LEI:
			opStackOfs -= 2;
			if ( r1 <= r0 ) {
				programCounter = r2;	//vm->instructionPointers[r2];
				DISPATCH();
			} else {
				programCounter += 1;
				DISPATCH();
			}

		L_OP_GTI:
			opStackOfs -= 2;
			if ( r1 > r0 ) {
				programCounter = r2;	//vm->instructionPointers[r2];
				DISPATCH();
			} else {
				programCounter += 1;
				DISPATCH();
			}

		L_OP_GEI:
			opStackOfs -= 2;
			if ( r1 >= r0 ) {
				programCounter = r2;	//vm->instructionPointers[r2];
				DISPATCH();
			} else {
				programCounter += 1;
				DISPATCH();
			}

		L_OP_LTU:
			opStackOfs -= 2;
			if ( ((unsigned)r1) < ((unsigned)r0) ) {
				programCounter = r2;	//vm->instructionPointers[r2];
				DISPATCH();
			} else {
				programCounter += 1;
				DISPATCH();
			}

		L_OP_LEU:
			opStackOfs -= 2;
			if ( ((unsigned)r1) <= ((unsigned)r0) ) {
				programCounter = r2;	//vm->instructionPointers[r2];
				DISPATCH();
			} else {
				programCounter += 1;
				DISPATCH();
			}

		L_OP_GTU:
			opStackOfs -= 2;
			if ( ((unsigned)r1) > ((unsigned)r0) ) {
				programCounter = r2;	//vm->instructionPointers[r2];
				DISPATCH();
			} else {
				programCounter += 1;
				DISPATCH();
			}

		L_OP_GEU:
			opStackOfs -= 2;
			if ( ((unsigned)r1) >= ((unsigned)r0) ) {
				programCounter = r2;	//vm->instructionPointers[r2];
				DISPATCH();
			} else {
				programCounter += 1;
				DISPATCH();
			}

		L_OP_EQF:
			opStackOfs -= 2;
			
			if(((float *) opStack)[(uint8_t) (opStackOfs + 1)] == ((float *) opStack)[(uint8_t) (opStackOfs + 2)])
			{
				programCounter = r2;	//vm->instructionPointers[r2];
				DISPATCH();
			} else {
				programCounter += 1;
				DISPATCH();
			}

		L_OP_NEF:
			opStackOfs -= 2;

			if(((float *) opStack)[(uint8_t) (opStackOfs + 1)] != ((float *) opStack)[(uint8_t) (opStackOfs + 2)])
			{
				programCounter = r2;	//vm->instructionPointers[r2];
				DISPATCH();
			} else {
				programCounter += 1;
				DISPATCH();
			}

		L_OP_LTF:
			opStackOfs -= 2;

			if(((float *) opStack)[(uint8_t) (opStackOfs + 1)] < ((float *) opStack)[(uint8_t) (opStackOfs + 2)])
			{
				programCounter = r2;	//vm->instructionPointers[r2];
				DISPATCH();
			} else {
				programCounter += 1;
				DISPATCH();
			}

		L_OP_LEF:
			opStackOfs -= 2;

			if(((float *) opStack)[(uint8_t) ((uint8_t) (opStackOfs + 1))] <= ((float *) opStack)[(uint8_t) ((uint8_t) (opStackOfs + 2))])
			{
				programCounter = r2;	//vm->instructionPointers[r2];
				DISPATCH();
			} else {
				programCounter += 1;
				DISPATCH();
			}

		L_OP_GTF:
			opStackOfs -= 2;

			if(((float *) opStack)[(uint8_t) (opStackOfs + 1)] > ((float *) opStack)[(uint8_t) (opStackOfs + 2)])
			{
				programCounter = r2;	//vm->instructionPointers[r2];
				DISPATCH();
			} else {
				programCounter += 1;
				DISPATCH();
			}

		L_OP_GEF:
			opStackOfs -= 2;

			if(((float *) opStack)[(uint8_t) (opStackOfs + 1)] >= ((float *) opStack)[(uint8_t) (opStackOfs + 2)])
			{
				programCounter = r2;	//vm->instructionPointers[r2];
				DISPATCH();
			} else {
				programCounter += 1;
				DISPATCH();
			}


		//===================================================================

		L_OP_NEGI:
			opStack[opStackOfs] = -r0;
			DISPATCH();
		L_OP_ADD:
			opStackOfs--;
			opStack[opStackOfs] = r1 + r0;
			DISPATCH();
		L_OP_SUB:
			opStackOfs--;
			opStack[opStackOfs] = r1 - r0;
			DISPATCH();
		L_OP_DIVI:
			opStackOfs--;
			opStack[opStackOfs] = r1 / r0;
			DISPATCH();
		L_OP_DIVU:
			opStackOfs--;
			opStack[opStackOfs] = ((unsigned) r1) / ((unsigned) r0);
			DISPATCH();
		L_OP_MODI:
			opStackOfs--;
			opStack[opStackOfs] = r1 % r0;
			DISPATCH();
		L_OP_MODU:
			opStackOfs--;
			opStack[opStackOfs] = ((unsigned) r1) % ((unsigned) r0);
			DISPATCH();
		L_OP_MULI:
			opStackOfs--;
			opStack[opStackOfs] = r1 * r0;
			DISPATCH();
		L_OP_MULU:
			opStackOfs--;
			opStack[opStackOfs] = ((unsigned) r1) * ((unsigned) r0);
			DISPATCH();

		L_OP_BAND:
			opStackOfs--;
			opStack[opStackOfs] = ((unsigned) r1) & ((unsigned) r0);
			DISPATCH();
		L_OP_BOR:
			opStackOfs--;
			opStack[opStackOfs] = ((unsigned) r1) | ((unsigned) r0);
			DISPATCH();
		L_OP_BXOR:
			opStackOfs--;
			opStack[opStackOfs] = ((unsigned) r1) ^ ((unsigned) r0);
			DISPATCH();
		L_OP_BCOM:
			opStack[opStackOfs] = ~((unsigned) r0);
			DISPATCH();

		L_OP_LSH:
			opStackOfs--;
			opStack[opStackOfs] = r1 << r0;
			DISPATCH();
		L_OP_RSHI:
			opStackOfs--;
			opStack[opStackOfs] = r1 >> r0;
			DISPATCH();
		L_OP_RSHU:
			opStackOfs--;
			opStack[opStackOfs] = ((unsigned) r1) >> r0;
			DISPATCH();

		L_OP_NEGF:
			((float *) opStack)[opStackOfs] =  -((float *) opStack)[opStackOfs];
			DISPATCH();
		L_OP_ADDF:
			opStackOfs--;
			((float *) opStack)[opStackOfs] = ((float *) opStack)[opStackOfs] + ((float *) opStack)[(uint8_t) (opStackOfs + 1)];
			DISPATCH();
		L_OP_SUBF:
			opStackOfs--;
			((float *) opStack)[opStackOfs] = ((float *) opStack)[opStackOfs] - ((float *) opStack)[(uint8_t) (opStackOfs + 1)];
			DISPATCH();
		L_OP_DIVF:
			opStackOfs--;
			((float *) opStack)[opStackOfs] = ((float *) opStack)[opStackOfs] / ((float *) opStack)[(uint8_t) (opStackOfs + 1)];
			DISPATCH();
		L_OP_MULF:
			opStackOfs--;
			((float *) opStack)[opStackOfs] = ((float *) opStack)[opStackOfs] * ((float *) opStack)[(uint8_t) (opStackOfs + 1)];
			DISPATCH();

		L_OP_CVIF:
			((float *) opStack)[opStackOfs] = (float) opStack[opStackOfs];
			DISPATCH();
		L_OP_CVFI:
			opStack[opStackOfs] = Q_ftol(((float *) opStack)[opStackOfs]);
			DISPATCH();
		L_OP_SEX8:
			opStack[opStackOfs] = (signed char) opStack[opStackOfs];
			DISPATCH();
		L_OP_SEX16:
			opStack[opStackOfs] = (short) opStack[opStackOfs];
			DISPATCH();
#undef DISPATCH
#undef DISPATCH2
    }
bad_opcode:
    Com_Error(ERR_DROP,"Bad VM instruction %u",opcode);
    return 0;
done:
    if(vmprof) q3_vm_us+=zzq_us_now()-vmstamp;
	vm->currentlyInterpreting = qfalse;

	if (opStackOfs != 1 || *opStack != 0xDEADBEEF)
		Com_Error(ERR_DROP, "Interpreter error: opStack[0] = %X, opStackOfs = %d", opStack[0], opStackOfs);

	vm->programStack = stackOnEntry;

	// return the result
	return opStack[opStackOfs];
}

#undef r2
