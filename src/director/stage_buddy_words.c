/* stage_buddy.h: each in his own habit (docs/voice/rules.md, The guardians), as he joins MegaMan on a layer. */
#include "liberation_board.h"
#include "stage_buddy.h"

const char *stage_buddy_words(int navi) {
	switch (navi) {
	case MATE_PROTOMAN: return "...ProtoMan. We're headed the same way.|Keep up,MegaMan.";
	case MATE_GYROMAN: return "GyroMan,taking off!|I'll cover you from above!";
	case MATE_SEARCHMAN: return "SearchMan here.|Go on ahead. I have your back.";
	case MATE_NAPALMMAN: return "NapalmMan,locked and loaded!|Leave some viruses for me!";
	case MATE_MAGNETMAN: return "MagnetMan here!|I'm sticking with you for a while!";
	case MATE_MEDDY: return "Meddy here!|I'll come along,so don't get hurt!";
	case MATE_COLONEL: return "Colonel,reporting.|We'll clear this area together.";
	case MATE_SHADOWMAN: return "...ShadowMan.|I'll be right behind you.";
	case MATE_NUMBERMAN: return "NumberMan here!|Two Navis are 100% better than one!";
	case MATE_TOMAHAWKMAN: return "TomahawkMan's here!|Let's hunt some viruses,MegaMan!";
	case MATE_KNIGHTMAN: return "KnightMan,at your service.|I shall fight at your side!";
	case MATE_TOADMAN: return "Ribbit! ToadMan's here!|Let's make it a duet!";
	case MATE_HEATMAN: return "HeatMan's here!|Let's burn through this area!";
	case MATE_ELECMAN: return "...tzz. ElecMan.|I shall go with you a while.";
	case MATE_SLASHMAN: return "SlashMan's here!|Bet I delete more than you do!";
	case MATE_ERASEMAN: return "EraseMan... Keh heh.|I'll help you erase them...";
	case MATE_CHARGEMAN: return "Choo,choo! ChargeMan here!|Next stop,the exit!";
	default: return "I'll fight beside you!";
	}
}
