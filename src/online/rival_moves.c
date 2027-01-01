/* rival_moves.h. The ids are BN6's chip table's, looked at by their names and, used by side 1, one by one: what each reaches as
 * it was seen to (docs/rom/custom-crosses.md, His chips) */
#include "rival_moves.h"

#include <stddef.h>

#include "crossmod.h"

#define ROW(c, p)     { c, REACH_ROW, 0, BESIDE_NONE, p }
#define ANY(c, p)     { c, REACH_ANY, 0, BESIDE_NONE, p }
#define WIDE(c, p)    { c, REACH_NEAR, 1, BESIDE_FIRST, p }
#define LONG(c, p)    { c, REACH_NEAR, 2, BESIDE_NONE, p }
#define PULSE(c, p)   { c, REACH_NEAR, 2, BESIDE_LAST, p }
#define AT(c, n, p)   { c, REACH_AT, n, BESIDE_NONE, p }
#define STEP(p)       { 81, REACH_AT, 3, BESIDE_LAST, p }

enum { OF_SABER = CROSSMOD_BREAK + 1, OF_GUN, OF_GUN2, OF_GUN3, LISTS };
static const RivalMove moves[LISTS][RIVAL_KINDS] = {
	/* FireBrn1, MiniBomb; FireHit1, Spreadr1; FireSwrd, WaveArm1 */
	[CROSSMOD_FIRE] = { ROW(20, 50), AT(54, 3, 50), LONG(107, 60), ROW(9, 40), WIDE(76, 80), ROW(92, 70) },
	/* WideSht, AquaNdl1; BblStar1, TrnArrw1; AquaSwrd, WaveArm1 */
	[CROSSMOD_AQUA] = { ANY(23, 40), ROW(61, 20), ROW(27, 50), ROW(24, 30), WIDE(77, 80), ROW(92, 70) },
	/* Thunder, DolThdr1; ElcPuls1, AirShot; ElecSwrd, WaveArm1 */
	[CROSSMOD_ELEC] = { ANY(30, 40), ROW(31, 50), PULSE(34, 50), ROW(4, 40), WIDE(78, 80), ROW(92, 70) },
	/* CornSht1, Boomer; RlngLog1, RskyHny1; BambSwrd, WaveArm1 */
	[CROSSMOD_WOOD] = { ROW(64, 30), ANY(116, 50), ROW(40, 40), ROW(37, 10), WIDE(79, 80), ROW(92, 70) },
	/* AirShot, WindRack; Tornado, Spreadr1; StepSwrd, WaveArm1 */
	[CROSSMOD_WIND] = { ROW(4, 30), ANY(80, 40), AT(52, 2, 15), ROW(9, 40), STEP(70), ROW(92, 70) },
	/* DrilArm, Cannon; AirHocky, AuraHed1; IronShl1, TankCan1 */
	[CROSSMOD_BREAK] = { LONG(51, 40), ROW(1, 40), ROW(50, 30), ROW(95, 60), ROW(123, 60), ROW(12, 80) },
	/* LongSwrd, StepSwrd; WindRack, CrakShot; MoonBld, WideSwrd */
	[OF_SABER] = { LONG(73, 60), STEP(60), ANY(80, 50), ROW(89, 50), WIDE(84, 80), WIDE(72, 80) },
	/* Cannon, Vulcan1; Spreadr1, EnergBom; TankCan1, WaveArm1 */
	[OF_GUN] = { ROW(1, 40), ROW(5, 10), ROW(9, 50), AT(55, 3, 30), ROW(12, 80), ROW(92, 70) },
	/* Spreadr1, CrakShot; YoYo, MiniBomb; AuraHed1, WideSwrd */
	[OF_GUN2] = { ROW(9, 30), ROW(89, 40), AT(19, 3, 30), AT(54, 3, 60), ROW(95, 70), WIDE(72, 80) },
	/* AirShot, MiniBomb; Vulcan2, DublShot; WaveArm1, StepSwrd */
	[OF_GUN3] = { ROW(4, 30), AT(54, 3, 50), ROW(6, 15), ROW(90, 50), ROW(92, 70), STEP(80) },
};

const RivalMove *rival_move(uint8_t element, bool saber, uint32_t who, int kind) {
	const int list = element > CROSSMOD_NULL && element <= CROSSMOD_BREAK ? element : saber ? OF_SABER : OF_GUN + (int)(who % 3);
	return kind >= 0 && kind < RIVAL_KINDS ? &moves[list][kind] : NULL;
}
