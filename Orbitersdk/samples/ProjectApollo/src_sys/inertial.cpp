/***************************************************************************
This file is part of Project Apollo - NASSP
Copyright 2022

InertialData class is the common source of inertial acceleration data
for variety of instruments (e.g. IMU, EMS, etc.).

Project Apollo is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

Project Apollo is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Project Apollo; if not, write to the Free Software
Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

See http://nassp.sourceforge.net/license/ for more details.

**************************************************************************/

#include "inertial.h"
#include "papi.h"

InertialData::InertialData(VESSEL *vessel) {
	this->vessel = vessel;
	accel = _V(0.0, 0.0, 0.0);
	dVInitialized = false;
}

void InertialData::Timestep(double simdt) {
	VECTOR3 w, vel;

	vessel->GetWeightVector(w);
	vessel->GetGlobalVel(vel);
	vessel->GetRotationMatrix(rotmat);

	w = mul(rotmat, w) / vessel->GetMass();

	if (!dVInitialized) {
		lastWeight = w;
		lastGlobalVel = vel;
		lastSimDT = simdt;
		dVInitialized = true;
	}
	else {
		// Acceleration calculation, see IMU
		VECTOR3 dvel = (vel - lastGlobalVel) / lastSimDT;
		VECTOR3 dw1 = w - dvel;
		VECTOR3 dw2 = lastWeight - dvel;
		lastWeight = w;
		lastGlobalVel = vel;
		lastSimDT = simdt;

		// Transform to vessel coordinates
		VECTOR3 avg = (dw1 + dw2) / 2.0;
		accel = tmul(rotmat, avg);
	}
}

void InertialData::getAcceleration(VECTOR3 &acc) {
	acc.x = accel.x;
	acc.y = accel.y;
	acc.z = accel.z;
}

void InertialData::SaveState(FILEHANDLE scn){
	oapiWriteLine(scn, INERTIAL_DATA_START_STRING);
	oapiWriteScenario_int(scn, "DVINITIALIZED", (dVInitialized ? 1 : 0));
	papiWriteScenario_vec(scn, "LASTWEIGHT", lastWeight);
	papiWriteScenario_vec(scn, "LASTGLOBALVEL", lastGlobalVel);
	papiWriteScenario_double(scn, "LASTSIMDT", lastSimDT);

	oapiWriteLine(scn, INERTIAL_DATA_END_STRING);
}

void InertialData::LoadState(FILEHANDLE scn) {
	int i;
	char *line;

	while (oapiReadScenario_nextline(scn, line)) {
		if (!strnicmp(line, INERTIAL_DATA_END_STRING, sizeof(INERTIAL_DATA_END_STRING))) {
			return;
		}

		if (!strnicmp(line, "DVINITIALIZED", 13)) {
			sscanf(line + 13, "%i", &i);
			dVInitialized = (i == 1);
		}
		else if (!strnicmp(line, "LASTWEIGHT", 10)) {
			sscanf(line + 10, "%lf %lf %lf", &lastWeight.x, &lastWeight.y, &lastWeight.z);
		}
		else if (!strnicmp(line, "LASTGLOBALVEL", 13)) {
			sscanf(line + 13, "%lf %lf %lf", &lastGlobalVel.x, &lastGlobalVel.y, &lastGlobalVel.z);
		}
		else if (!strnicmp(line, "LASTSIMDT", 9)) {
			sscanf(line + 9, "%lf", &lastSimDT);
		}
	}
}