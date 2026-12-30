// =================================================================================================================================
// The MIT Lisence:
//
// Copyright (C) 2016 Jarmo Nikkanen
//
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation 
// files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, 
// modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software 
// is furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
// OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
// LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR
// IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
// =================================================================================================================================

#include "EphemProg.h"

namespace EphemProg
{

	void agcPolar2Cartesian_LH(VECTOR3* _pv, VECTOR3* _vv)
	{
		double cx = cos((*_pv).x), sx = sin((*_pv).x);
		double cy = sin((*_pv).y), sy = cos((*_pv).y);
		double r = (*_pv).z * AU;

		VECTOR3 _r = _V(sy * cx, cy, sy * sx);

		*_pv = _r * r;

		if (_vv == NULL) return;

		VECTOR3 _y = _V(-cy * cx, sy, -cy * sx);
		VECTOR3 _x = _V(-sx, 0, cx);

		*_vv = _r * ((*_vv).z * AU) + _y * (r * (*_vv).y) + _x * (r * (*_vv).x * sy);
	}

	// -------------------------------------------------------------------------------
	//
	int agcCelBody_LH(CELBODY* Cel, double mjd, int Flags, VECTOR3* Pos, VECTOR3* Vel)
	{

		if (Cel == NULL) assert(false);

		//
		// Local Variables and structures
		//
		struct s_ret {
			VECTOR3 TrPos;
			VECTOR3 TrVel;
			VECTOR3 BCPos;
			VECTOR3 BCVel;
		} ret;


		int info = Cel->clbkEphemeris(mjd, Flags, (double*)&ret);

		//
		// Data Conversions
		//
		if (info & EPHEM_POLAR) {
			if (info & EPHEM_TRUEVEL && info & EPHEM_TRUEPOS) agcPolar2Cartesian_LH(&ret.TrPos, &ret.TrVel);
			else if (info & EPHEM_TRUEPOS)				  agcPolar2Cartesian_LH(&ret.TrPos, NULL);

			if (info & EPHEM_BARYVEL && info & EPHEM_BARYPOS) agcPolar2Cartesian_LH(&ret.BCPos, &ret.BCVel);
			else if (info & EPHEM_TRUEPOS)                  agcPolar2Cartesian_LH(&ret.BCPos, NULL);
		}


		if (Flags & EPHEM_TRUEPOS) {

			if (info & EPHEM_TRUEPOS) {
				if (Pos) *Pos = ret.TrPos;
				if (Vel) *Vel = ret.TrVel;
				return info & (EPHEM_TRUEPOS | EPHEM_TRUEVEL);
			}
			else {
				if (Pos) *Pos = ret.BCPos;
				if (Vel) *Vel = ret.BCVel;
				return info & (EPHEM_BARYPOS | EPHEM_BARYVEL);
			}
		}

		if (Flags & EPHEM_BARYPOS) {

			if (info & EPHEM_BARYPOS) {
				if (Pos) *Pos = ret.BCPos;
				if (Vel) *Vel = ret.BCVel;
				return info & (EPHEM_BARYPOS | EPHEM_BARYVEL);
			}
			else {
				if (Pos) *Pos = ret.TrPos;
				if (Vel) *Vel = ret.TrVel;
				return info & (EPHEM_TRUEPOS | EPHEM_TRUEVEL);
			}
		}

		if (info & EPHEM_BARYPOS) {
			if (Pos) *Pos = ret.BCPos;
			if (Vel) *Vel = ret.BCVel;
			return info & (EPHEM_BARYPOS | EPHEM_BARYVEL);
		}

		if (Pos) *Pos = ret.TrPos;
		if (Vel) *Vel = ret.TrVel;
		return info & (EPHEM_TRUEPOS | EPHEM_TRUEVEL);
	}

}