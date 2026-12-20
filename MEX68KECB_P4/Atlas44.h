#pragma once
#include <stdint.h>
#include <cstring>
struct AtlasEntry44 {const char* mnemonic;const char* fr;const char* en;int lesson;const char* example;const char* flags;const char* filename;const char* source;const char* object;unsigned targetLine;bool expectedKnown;uint32_t expectedD0;bool guided;};
static constexpr AtlasEntry44 atlas44[]={
    {"ABCD","Addition BCD avec extension","BCD addition with extend",-1,"ABCD D1,D0","R ? S ? R","01_ABCD.asm","ORG $1400\nMOVEQ #$12,D0\nMOVEQ #$34,D1\nMOVE #4,CCR\nABCD D1,D0\nFIN: BRA.S FIN\n","C101",5,true,70u,false},
    {"ADD","Addition binaire","Binary addition",4,"ADD.L D1,D0","R R R R R","02_ADD.asm","ORG $1400\nMOVEQ #5,D0\nMOVEQ #3,D1\nADD.L D1,D0\nFIN: BRA.S FIN\n","D081",4,true,8u,false},
    {"ADDA","Addition a un registre adresse","Add to address register",-1,"ADDA.L D0,A0","U U U U U","03_ADDA.asm","ORG $1400\nLEA $2000,A0\nMOVEQ #4,D0\nADDA.L D0,A0\nFIN: BRA.S FIN\n","D1C0",4,true,4u,false},
    {"ADDI","Addition immediate","Immediate addition",28,"ADDI.L #3,D0","R R R R R","04_ADDI.asm","ORG $1400\nMOVEQ #5,D0\nADDI.L #3,D0\nFIN: BRA.S FIN\n","0680 0000 0003",3,true,8u,false},
    {"ADDQ","Addition rapide de 1 a 8","Quick add from 1 to 8",0,"ADDQ.L #3,D0","R R R R R*","05_ADDQ.asm","ORG $1400\nMOVEQ #5,D0\nADDQ.L #3,D0\nFIN: BRA.S FIN\n","5680",3,true,8u,false},
    {"ADDX","Addition avec extension X","Addition with extend X",-1,"ADDX.L D1,D0","R R S R R","06_ADDX.asm","ORG $1400\nMOVEQ #3,D0\nMOVEQ #4,D1\nMOVE #$14,CCR\nADDX.L D1,D0\nFIN: BRA.S FIN\n","D181",5,true,8u,false},
    {"AND","ET logique","Logical AND",-1,"AND.B D1,D0","U R R 0 0","07_AND.asm","ORG $1400\nMOVEQ #$5A,D0\nMOVEQ #$0F,D1\nAND.B D1,D0\nFIN: BRA.S FIN\n","C001",4,true,10u,false},
    {"ANDI","ET immediat","Immediate AND",14,"ANDI.B #$0F,D0","U R R 0 0*","08_ANDI.asm","ORG $1400\nMOVEQ #$5A,D0\nANDI.B #$0F,D0\nFIN: BRA.S FIN\n","0200 000F",3,true,10u,false},
    {"ASL","Decalage arithmetique gauche","Arithmetic shift left",-1,"ASL.L #1,D0","R R R R R*","09_ASL.asm","ORG $1400\nMOVEQ #3,D0\nASL.L #1,D0\nFIN: BRA.S FIN\n","E380",3,true,6u,false},
    {"ASR","Decalage arithmetique droite","Arithmetic shift right",21,"ASR.L #1,D0","R R R 0 R*","10_ASR.asm","ORG $1400\nMOVEQ #-8,D0\nASR.L #1,D0\nFIN: BRA.S FIN\n","E280",3,true,4294967292u,false},
    {"Bcc","Branchement si condition CCR vraie","Branch if CCR condition is true",5,"BEQ.S TAKEN","U U U U U","11_BCC.asm","ORG $1400\nMOVEQ #0,D0\nTST.L D0\nBEQ.S TAKEN\nMOVEQ #99,D0\nTAKEN: NOP\nFIN: BRA.S FIN\n","6702",4,true,0u,false},
    {"BCHG","Inverse un bit, Z indique son ancien etat","Toggle bit, Z reflects old bit",70,"BCHG #2,D0","U U R U U","12_BCHG.asm","ORG $1400\nMOVEQ #4,D0\nBCHG #2,D0\nFIN: BRA.S FIN\n","0840 0002",3,true,0u,false},
    {"BCLR","Efface un bit, Z indique son ancien etat","Clear bit, Z reflects old bit",19,"BCLR #2,D0","U U R U U","13_BCLR.asm","ORG $1400\nMOVEQ #4,D0\nBCLR #2,D0\nFIN: BRA.S FIN\n","0880 0002",3,true,0u,false},
    {"BRA","Branchement inconditionnel","Unconditional branch",0,"BRA.S TAKEN","U U U U U","14_BRA.asm","ORG $1400\nMOVEQ #1,D0\nBRA.S TAKEN\nMOVEQ #99,D0\nTAKEN: NOP\nFIN: BRA.S FIN\n","6002",3,true,1u,false},
    {"BSET","Positionne un bit, Z indique son ancien etat","Set bit, Z reflects old bit",19,"BSET #2,D0","U U R U U","15_BSET.asm","ORG $1400\nMOVEQ #0,D0\nBSET #2,D0\nFIN: BRA.S FIN\n","08C0 0002",3,true,4u,false},
    {"BSR","Appel relatif, empile le retour","Relative call, pushes return address",6,"BSR.S SUBR","U U U U U","16_BSR.asm","ORG $1400\nLEA $7E00,A7\nMOVEQ #1,D0\nBSR.S SUBR\nBRA.S FIN\nSUBR: ADDQ.L #1,D0\nRTS\nFIN: BRA.S FIN\n","6102",4,true,1u,false},
    {"BTST","Teste un bit sans le modifier","Test bit without changing it",18,"BTST #2,D0","U U R U U","17_BTST.asm","ORG $1400\nMOVEQ #4,D0\nBTST #2,D0\nFIN: BRA.S FIN\n","0800 0002",3,true,4u,false},
    {"CHK","Exception si Dn.W < 0 ou > borne","Trap if Dn.W < 0 or > bound",-1,"CHK.W #5,D0","U C ? ? ?","18_CHK.asm","ORG $1400\nMOVEQ #3,D0\nCHK.W #5,D0\nFIN: BRA.S FIN\n","41BC 0005",3,true,3u,false},
    {"CLR","Met la destination a zero","Clear destination to zero",7,"CLR.L D0","U 0 1 0 0","19_CLR.asm","ORG $1400\nMOVEQ #5,D0\nCLR.L D0\nFIN: BRA.S FIN\n","4280",3,true,0u,false},
    {"CMP","Compare par soustraction sans stockage","Compare by subtraction without storing",-1,"CMP.L D1,D0","U R R R R","20_CMP.asm","ORG $1400\nMOVEQ #5,D0\nMOVEQ #3,D1\nCMP.L D1,D0\nFIN: BRA.S FIN\n","B081",4,true,5u,false},
    {"CMPA","Compare un registre adresse","Compare address register",-1,"CMPA.L #$2000,A0","U R R R R","21_CMPA.asm","ORG $1400\nLEA $2000,A0\nMOVEQ #0,D0\nCMPA.L #$2000,A0\nFIN: BRA.S FIN\n","B1FC 0000 2000",4,true,0u,false},
    {"CMPI","Compare avec une constante","Compare immediate",5,"CMPI.L #5,D0","U R R R R","22_CMPI.asm","ORG $1400\nMOVEQ #5,D0\nCMPI.L #5,D0\nFIN: BRA.S FIN\n","0C80 0000 0005",3,true,5u,false},
    {"CMPM","Compare deux operandes memoire postincrementes","Compare postincrement memory operands",-1,"CMPM.W (A0)+,(A1)+","U R R R R","23_CMPM.asm","ORG $1400\nLEA $2000,A0\nLEA $2002,A1\nMOVE.W #$1234,(A0)\nMOVE.W #$1234,(A1)\nMOVEQ #0,D0\nCMPM.W (A0)+,(A1)+\nFIN: BRA.S FIN\n","B348",7,true,0u,false},
    {"DBcc","Si condition fausse, decompte mot faible","If condition false, decrement low word",1,"DBRA D0,FIN","U U U U U","24_DBCC.asm","ORG $1400\nMOVEQ #2,D0\nDBRA D0,FIN\nFIN: BRA.S FIN\n","51C8 0002",3,true,1u,false},
    {"DIVS","Division signee 32 par 16 bits","Signed 32 by 16 bit division",-1,"DIVS.W #3,D0","U C C C 0","25_DIVS.asm","ORG $1400\nMOVEQ #-12,D0\nDIVS.W #3,D0\nFIN: BRA.S FIN\n","81FC 0003",3,true,65532u,false},
    {"DIVU","Division non signee 32 par 16 bits","Unsigned 32 by 16 bit division",2,"DIVU.W #4,D0","U C C C 0","26_DIVU.asm","ORG $1400\nMOVEQ #13,D0\nDIVU.W #4,D0\nFIN: BRA.S FIN\n","80FC 0004",3,true,65539u,false},
    {"EOR","OU exclusif","Exclusive OR",-1,"EOR.B D1,D0","U R R 0 0","27_EOR.asm","ORG $1400\nMOVEQ #$55,D0\nMOVEQ #$0F,D1\nEOR.B D1,D0\nFIN: BRA.S FIN\n","B300",4,true,90u,false},
    {"EORI","OU exclusif immediat","Immediate exclusive OR",16,"EORI.B #$0F,D0","U R R 0 0*","28_EORI.asm","ORG $1400\nMOVEQ #$55,D0\nEORI.B #$0F,D0\nFIN: BRA.S FIN\n","0A00 000F",3,true,90u,false},
    {"EXG","Echange deux registres 32 bits","Exchange two 32-bit registers",41,"EXG D0,D1","U U U U U","29_EXG.asm","ORG $1400\nMOVEQ #1,D0\nMOVEQ #2,D1\nEXG D0,D1\nFIN: BRA.S FIN\n","C141",4,true,2u,false},
    {"EXT","Extension du signe","Sign extension",39,"EXT.W D0","U R R 0 0","30_EXT.asm","ORG $1400\nMOVEQ #0,D0\nMOVE.B #$80,D0\nEXT.W D0\nFIN: BRA.S FIN\n","4880",4,true,65408u,false},
    {"ILLEGAL","Declenche exception instruction illegale","Raise illegal instruction exception",-1,"ILLEGAL","exception*","31_ILLEGAL.asm","ORG $1400\nMOVEQ #0,D0\n    ILLEGAL\nFIN: BRA.S FIN\n","4AFC",3,false,0u,true},
    {"JMP","Saut absolu ou indirect","Jump to effective address",47,"JMP FIN","U U U U U","32_JMP.asm","ORG $1400\nMOVEQ #1,D0\nJMP FIN\nFIN: BRA.S FIN\n","4EF9 0000 1408",3,true,1u,false},
    {"JSR","Appel, empile adresse retour","Call, pushes return address",46,"JSR SUBR","U U U U U","33_JSR.asm","ORG $1400\nLEA $7E00,A7\nMOVEQ #1,D0\nJSR SUBR\nBRA.S FIN\nSUBR: ADDQ.L #1,D0\nRTS\nFIN: BRA.S FIN\n","4EB9 0000 1410",4,true,1u,false},
    {"LEA","Calcule une adresse effective","Load effective address",3,"LEA $2000,A0","U U U U U","34_LEA.asm","ORG $1400\nMOVEQ #0,D0\nLEA $2000,A0\nFIN: BRA.S FIN\n","41F9 0000 2000",3,true,0u,false},
    {"LINK","Cree un cadre de pile","Create stack frame",45,"LINK A6,#-8","U U U U U","35_LINK.asm","ORG $1400\nLEA $7E00,A7\nLEA $2000,A6\nMOVEQ #0,D0\nLINK A6,#-8\nUNLK A6\nFIN: BRA.S FIN\n","4E56 FFF8",5,true,0u,false},
    {"LSL","Decalage logique gauche","Logical shift left",20,"LSL.L #1,D0","R R R 0 R*","36_LSL.asm","ORG $1400\nMOVEQ #3,D0\nLSL.L #1,D0\nFIN: BRA.S FIN\n","E388",3,true,6u,false},
    {"LSR","Decalage logique droite","Logical shift right",37,"LSR.L #1,D0","R R R 0 R*","37_LSR.asm","ORG $1400\nMOVEQ #8,D0\nLSR.L #1,D0\nFIN: BRA.S FIN\n","E288",3,true,4u,false},
    {"MOVE","Transfert de donnees","Transfer data",3,"MOVE.W #$1234,D0","U R R 0 0*","38_MOVE.asm","ORG $1400\nMOVEQ #0,D0\nMOVE.W #$1234,D0\nFIN: BRA.S FIN\n","303C 1234",3,true,4660u,false},
    {"MOVEA","Transfert vers registre adresse","Move to address register",45,"MOVEA.L #$2000,A0","U U U U U","39_MOVEA.asm","ORG $1400\nMOVEQ #0,D0\nMOVEA.L #$2000,A0\nFIN: BRA.S FIN\n","207C 0000 2000",3,true,0u,false},
    {"MOVEM","Transfert de plusieurs registres","Move multiple registers",50,"MOVEM.L (A0),D0-D1","U U U U U","40_MOVEM.asm","ORG $1400\nMOVEQ #1,D0\nMOVEQ #2,D1\nLEA $2000,A0\nMOVEM.L D0-D1,(A0)\nMOVEQ #0,D0\nMOVEQ #0,D1\nMOVEM.L (A0),D0-D1\nFIN: BRA.S FIN\n","4CD0 0003",8,true,1u,false},
    {"MOVEP","Transfert d'octets espaces de deux adresses","Move bytes at alternate addresses",-1,"MOVEP.W 0(A0),D0","U U U U U","41_MOVEP.asm","ORG $1400\nLEA $2000,A0\nMOVE.B #$12,(A0)\nMOVE.B #$34,2(A0)\nMOVEQ #0,D0\nMOVEP.W 0(A0),D0\nFIN: BRA.S FIN\n","0108 0000",6,true,4660u,false},
    {"MOVEQ","Charge un immediat signe sur 32 bits","Load sign-extended immediate",0,"MOVEQ #-5,D0","U R R 0 0","42_MOVEQ.asm","ORG $1400\nMOVEQ #0,D0\nMOVEQ #-5,D0\nFIN: BRA.S FIN\n","70FB",3,true,4294967291u,false},
    {"MULS","Produit signe de deux mots","Signed product of two words",31,"MULS.W #3,D0","U R R 0 0","43_MULS.asm","ORG $1400\nMOVEQ #-6,D0\nMULS.W #3,D0\nFIN: BRA.S FIN\n","C1FC 0003",3,true,4294967278u,false},
    {"MULU","Produit non signe de deux mots","Unsigned product of two words",2,"MULU.W #3,D0","U R R 0 0","44_MULU.asm","ORG $1400\nMOVEQ #6,D0\nMULU.W #3,D0\nFIN: BRA.S FIN\n","C0FC 0003",3,true,18u,false},
    {"NBCD","Negation BCD avec X","BCD negate with X",-1,"NBCD D0","R ? S ? R","45_NBCD.asm","ORG $1400\nMOVEQ #$12,D0\nMOVE #4,CCR\nNBCD D0\nFIN: BRA.S FIN\n","4800",4,true,136u,false},
    {"NEG","Negation arithmetique","Arithmetic negate",33,"NEG.L D0","R R R R R","46_NEG.asm","ORG $1400\nMOVEQ #5,D0\nNEG.L D0\nFIN: BRA.S FIN\n","4480",3,true,4294967291u,false},
    {"NEGX","Negation avec extension X","Negate with extend X",-1,"NEGX.L D0","R R S R R","47_NEGX.asm","ORG $1400\nMOVEQ #5,D0\nMOVE #$14,CCR\nNEGX.L D0\nFIN: BRA.S FIN\n","4080",4,true,4294967290u,false},
    {"NOP","Aucune operation","No operation",23,"NOP","U U U U U","48_NOP.asm","ORG $1400\nMOVEQ #5,D0\nNOP\nFIN: BRA.S FIN\n","4E71",3,true,5u,false},
    {"NOT","Complement bit a bit","Bitwise complement",17,"NOT.B D0","U R R 0 0","49_NOT.asm","ORG $1400\nMOVEQ #0,D0\nNOT.B D0\nFIN: BRA.S FIN\n","4600",3,true,255u,false},
    {"OR","OU logique","Logical OR",-1,"OR.B D1,D0","U R R 0 0","50_OR.asm","ORG $1400\nMOVEQ #$50,D0\nMOVEQ #$0F,D1\nOR.B D1,D0\nFIN: BRA.S FIN\n","8001",4,true,95u,false},
    {"ORI","OU immediat","Immediate OR",15,"ORI.B #$0F,D0","U R R 0 0*","51_ORI.asm","ORG $1400\nMOVEQ #$50,D0\nORI.B #$0F,D0\nFIN: BRA.S FIN\n","0000 000F",3,true,95u,false},
    {"PEA","Empile adresse effective","Push effective address",49,"PEA $2000","U U U U U","52_PEA.asm","ORG $1400\nLEA $7E00,A7\nMOVEQ #0,D0\nPEA $2000\nADDQ.L #4,A7\nFIN: BRA.S FIN\n","4879 0000 2000",4,true,0u,false},
    {"RESET","Reinitialise peripheriques, privilegie","Reset peripherals, privileged",-1,"RESET","U U U U U","53_RESET.asm","ORG $1400\nMOVEQ #0,D0\nRESET\nFIN: BRA.S FIN\n","4E70",3,false,0u,true},
    {"ROL","Rotation gauche sans X","Rotate left without X",10,"ROL.B #1,D0","U R R 0 R","54_ROL.asm","ORG $1400\nMOVEQ #0,D0\nMOVE.B #$81,D0\nROL.B #1,D0\nFIN: BRA.S FIN\n","E318",4,true,3u,false},
    {"ROR","Rotation droite sans X","Rotate right without X",-1,"ROR.B #1,D0","U R R 0 R","55_ROR.asm","ORG $1400\nMOVEQ #1,D0\nROR.B #1,D0\nFIN: BRA.S FIN\n","E218",3,true,128u,false},
    {"ROXL","Rotation gauche a travers X","Rotate left through X",-1,"ROXL.B #1,D0","R R R 0 R*","56_ROXL.asm","ORG $1400\nMOVEQ #$40,D0\nMOVE #$10,CCR\nROXL.B #1,D0\nFIN: BRA.S FIN\n","E310",4,true,129u,false},
    {"ROXR","Rotation droite a travers X","Rotate right through X",-1,"ROXR.B #1,D0","R R R 0 R*","57_ROXR.asm","ORG $1400\nMOVEQ #2,D0\nMOVE #$10,CCR\nROXR.B #1,D0\nFIN: BRA.S FIN\n","E210",4,true,129u,false},
    {"RTE","Restaure SR et PC, privilegie","Restore SR and PC, privileged",-1,"RTE","SR","58_RTE.asm","ORG $1400\nLEA $7E00,A7\nMOVE.L #FIN,-(A7)\nMOVE.W #$2700,-(A7)\nMOVEQ #0,D0\nRTE\nFIN: BRA.S FIN\n","4E73",6,true,0u,true},
    {"RTR","Restaure CCR et PC","Restore CCR and PC",-1,"RTR","CCR","59_RTR.asm","ORG $1400\nLEA $7E00,A7\nMOVE.L #FIN,-(A7)\nMOVE.W #$0004,-(A7)\nMOVEQ #0,D0\nRTR\nFIN: BRA.S FIN\n","4E77",6,true,0u,true},
    {"RTS","Retour de sous-programme","Return from subroutine",6,"RTS","U U U U U","60_RTS.asm","ORG $1400\nLEA $7E00,A7\nMOVE.L #FIN,-(A7)\nMOVEQ #0,D0\nRTS\nFIN: BRA.S FIN\n","4E75",5,true,0u,false},
    {"SBCD","Soustraction BCD avec X","BCD subtraction with X",-1,"SBCD D1,D0","R ? S ? R","61_SBCD.asm","ORG $1400\nMOVEQ #$42,D0\nMOVEQ #$12,D1\nMOVE #4,CCR\nSBCD D1,D0\nFIN: BRA.S FIN\n","8101",5,true,48u,false},
    {"Scc","Octet FF si condition vraie, sinon 00","Byte FF if condition true, otherwise 00",24,"SEQ D0","U U U U U","62_SCC.asm","ORG $1400\nMOVEQ #0,D0\nTST.L D0\nSEQ D0\nFIN: BRA.S FIN\n","57C0",4,true,255u,false},
    {"STOP","Charge SR et suspend CPU, privilegie","Load SR and stop CPU, privileged",-1,"STOP #$2700","SR","63_STOP.asm","ORG $1400\nMOVEQ #0,D0\nSTOP #$2700\nFIN: BRA.S FIN\n","4E72 2700",3,false,0u,true},
    {"SUB","Soustraction binaire","Binary subtraction",-1,"SUB.L D1,D0","R R R R R","64_SUB.asm","ORG $1400\nMOVEQ #5,D0\nMOVEQ #3,D1\nSUB.L D1,D0\nFIN: BRA.S FIN\n","9081",4,true,2u,false},
    {"SUBA","Soustraction registre adresse","Subtract from address register",-1,"SUBA.L D0,A0","U U U U U","65_SUBA.asm","ORG $1400\nLEA $2004,A0\nMOVEQ #4,D0\nSUBA.L D0,A0\nFIN: BRA.S FIN\n","91C0",4,true,4u,false},
    {"SUBI","Soustraction immediate","Immediate subtraction",29,"SUBI.L #3,D0","R R R R R","66_SUBI.asm","ORG $1400\nMOVEQ #5,D0\nSUBI.L #3,D0\nFIN: BRA.S FIN\n","0480 0000 0003",3,true,2u,false},
    {"SUBQ","Soustraction rapide de 1 a 8","Quick subtract from 1 to 8",1,"SUBQ.L #3,D0","R R R R R*","67_SUBQ.asm","ORG $1400\nMOVEQ #5,D0\nSUBQ.L #3,D0\nFIN: BRA.S FIN\n","5780",3,true,2u,false},
    {"SUBX","Soustraction avec extension X","Subtract with extend X",-1,"SUBX.L D1,D0","R R S R R","68_SUBX.asm","ORG $1400\nMOVEQ #5,D0\nMOVEQ #3,D1\nMOVE #$14,CCR\nSUBX.L D1,D0\nFIN: BRA.S FIN\n","9181",5,true,1u,false},
    {"SWAP","Echange les deux mots de Dn","Exchange upper and lower words of Dn",32,"SWAP D0","U R R 0 0","69_SWAP.asm","ORG $1400\nMOVE.L #$12345678,D0\nSWAP D0\nFIN: BRA.S FIN\n","4840",3,true,1450709556u,false},
    {"TAS","Teste octet puis positionne bit 7","Test byte then set bit 7",-1,"TAS D0","U R R 0 0","70_TAS.asm","ORG $1400\nMOVEQ #0,D0\nTAS D0\nFIN: BRA.S FIN\n","4AC0",3,true,128u,false},
    {"TRAP","Exception logicielle vecteur 32+n","Software exception vector 32+n",-1,"TRAP #0","exception*","71_TRAP.asm","ORG $1400\nMOVEQ #0,D0\nTRAP #0\nFIN: BRA.S FIN\n","4E40",3,false,0u,true},
    {"TRAPV","Exception si V est positionne","Trap if overflow V is set",-1,"TRAPV","exception*","72_TRAPV.asm","ORG $1400\nMOVEQ #0,D0\nMOVE #2,CCR\nTRAPV\nFIN: BRA.S FIN\n","4E76",4,false,0u,true},
    {"TST","Teste signe et zero","Test sign and zero",22,"TST.L D0","U R R 0 0","73_TST.asm","ORG $1400\nMOVEQ #-1,D0\nTST.L D0\nFIN: BRA.S FIN\n","4A80",3,true,4294967295u,false},
    {"UNLK","Libere un cadre de pile","Release stack frame",45,"UNLK A6","U U U U U","74_UNLK.asm","ORG $1400\nLEA $7E00,A7\nLEA $2000,A6\nLINK A6,#-8\nMOVEQ #0,D0\nUNLK A6\nFIN: BRA.S FIN\n","4E5E",6,true,0u,false},
};
static constexpr unsigned atlasCount44=sizeof(atlas44)/sizeof(*atlas44);

// Resolve the disassembler's actual mnemonic, not operands or source text.
static inline int atlasLookup45(const char* instruction) {
    if(!instruction) return -1;
    while(*instruction==' '||*instruction=='\t') ++instruction;
    char mnemonic[16]{}; unsigned n=0;
    while((*instruction>='a'&&*instruction<='z')||(*instruction>='A'&&*instruction<='Z')) {
        if(n+1>=sizeof mnemonic)return -1;
        char c=*instruction++; mnemonic[n++]=(c>='a'&&c<='z')?char(c-'a'+'A'):c;
    }
    if(!n||(*instruction && *instruction!='.' && *instruction!=' ' && *instruction!='\t'))return -1;
    auto index=[](const char* key)->int {
        for(unsigned i=0;i<atlasCount44;++i) {
            char canonical[16]{};
            const char* p=atlas44[i].mnemonic;unsigned j=0;
            for(;p[j]&&j+1<sizeof canonical;++j)canonical[j]=p[j]>='a'&&p[j]<='z'?char(p[j]-'a'+'A'):p[j];
            if(!strcmp(canonical,key))return int(i);
        }
        return -1;
    };
    const int exact=index(mnemonic); if(exact>=0)return exact;
    const char* conditions[]={"T","F","HI","LS","CC","CS","NE","EQ","VC","VS","PL","MI","GE","LT","GT","LE","HS","LO"};
    const char* prefix[]={"B","DB","S"}; const char* family[]={"BCC","DBCC","SCC"};
    for(unsigned i=0;i<3;++i) {
        const size_t len=strlen(prefix[i]);
        if(strncmp(mnemonic,prefix[i],len))continue;
        for(unsigned j=i==0?2:0;j<sizeof conditions/sizeof *conditions;++j)
            if(!strcmp(mnemonic+len,conditions[j]))return index(family[i]);
    }
    if(!strcmp(mnemonic,"DBRA"))return index("DBCC");
    return -1;
}
