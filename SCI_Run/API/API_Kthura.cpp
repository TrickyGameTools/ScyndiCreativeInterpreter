// License:
// 
// Scyndi's Creative Interpreter
// Kthura API
// 
// 
// 
// 	(c) Jeroen P. Broks, 2023, 2024, 2025, 2026
// 
// 		This program is free software: you can redistribute it and/or modify
// 		it under the terms of the GNU General Public License as published by
// 		the Free Software Foundation, either version 3 of the License, or
// 		(at your option) any later version.
// 
// 		This program is distributed in the hope that it will be useful,
// 		but WITHOUT ANY WARRANTY; without even the implied warranty of
// 		MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// 		GNU General Public License for more details.
// 		You should have received a copy of the GNU General Public License
// 		along with this program.  If not, see <http://www.gnu.org/licenses/>.
// 
// 	Please note that some references to data like pictures or audio, do not automatically
// 	fall under this licenses. Mostly this is noted in the respective files.
// 
// Version: 26.12.31
// End License


#include <SlyvHSVRGB.hpp>

#include <Lunatic.hpp>

#include <Kthura_Draw_TQSG.hpp>

#include <Kthura_Save.hpp>
#include <Kthura_Compiler.hpp>
#include <Kthura_Perlientje.hpp>
#include <Kthura_Export_XML.hpp>

#include "../SCI_Script.hpp"
#include "../SCI_Kthura.hpp"
#include "../SCI_Crash.hpp"
#include "../SCI_Graphics.hpp"

#include "API_JCR6.hpp"
using namespace Slyvina;
using namespace Slyvina::Units;
using namespace Slyvina::Kthura;
using namespace Slyvina::NSLunatic;

namespace Scyndi_CI {


	static int API_Kthura_Load(lua_State* L) {
		//printf("Kthura LoadRequest\n");
		auto
			MapTag = Lunatic_CheckString(L, 1),
			MapBundle = Lunatic_CheckString(L, 2);
		//printf("=> Go!\n");
		SCI_LoadKthura(MapTag, MapBundle);
		//printf("=> Done!\n");
		return 0;
	}

    static int API_Kthura_LoadReal(lua_State*L){
        auto
            MapTag = Lunatic_CheckString(L, 1),
            MapFile = Lunatic_CheckString(L,2),
            MapBundle = Lunatic_OptString(L, 3,"");
        SCI_LoadRealKthura(MapTag, MapFile, MapBundle);
        return 0;

    }

	static int API_Kthura_Pick(lua_State* L) {
		PickKthura(luaL_checkstring(L, 1));
		auto Lay = Lunatic_OptString(L, 2, "");
		if (Lay != "") PickKthuraLayer(Lay);
		return 0;
	}

	static int API_Kthura_PickLayer(lua_State* L) {
		PickKthuraLayer(luaL_checkstring(L, 1));
		return 0;
	}

	static int API_Kthura_CurrentMap(lua_State* L) {
		Lunatic_PushString(L, PickedMap());
		return 1;
	}

	static int API_Kthura_CurrentLayer(lua_State* L) {
		Lunatic_PushString(L, PickedLayer());
		return 1;
	}

	static int API_Kthura_LoadedMap(lua_State* L) {
		Lunatic_PushString(L, LastLoadedKthura());
		return 1;
	}

	static int API_Kthura_ColorByLabel(lua_State*L){
		auto
			ObjLabel{Lunatic_CheckString(L,1)};
		auto
			R{luaL_checkinteger(L,2)},
			G{luaL_checkinteger(L,3)},
			B{luaL_checkinteger(L,4)};
		auto
			Lay{GetKthuraLayer()};
		auto LO{Lay->CopyLabelMap(ObjLabel)};
		for (auto o:LO){
			o->r(R);
			o->g(G);
			o->b(B);
		}
		return 0;
	}

static int API_Kthura_TexByLabel(lua_State*L){
		auto
			ObjLabel{Lunatic_CheckString(L,1)},
			ObjTex{Lunatic_CheckString(L,2)},
			ObjKind{Upper(Lunatic_OptString(L,3,"*"))};
		auto
			Lay{GetKthuraLayer()};
		auto
			LO{Lay->CopyLabelMap(ObjLabel)};
		for (auto o:LO){
			if (ObjKind=="*" || Upper(o->SKind())==ObjKind) o->texture(ObjTex);
		}
		return 0;
}

static int API_Kthura_ObjByLabel(lua_State*L) {
	static std::vector<int> ret{};
	static std::map<std::string,int> WTD2N { {"RESET",1},{"CLEAR",1},{"COPY",2},{"SIZE",3}, {"COUNT",3}, {"GET",4} };
	auto Lay{GetKthuraLayer()};
	auto WTD{Upper(Lunatic_CheckString(L,1))};
	if (!WTD2N.count(WTD)) { luaL_error(L,"Unknown ObjByLevel command: %s",WTD.c_str()); return 0; }
	switch (WTD2N[WTD]) {
	case 1:
		ret.clear();
		return 0;
	case 2:{
		auto l{Lunatic_CheckString(L,2)};
		auto cpy = Lay->CopyLabelMap(l);
		ret.clear();
		for(auto o:cpy) ret.push_back(o->ID());
	}
		// FALLTHROUGH! NO BREAK!
	case 3:
		lua_pushinteger(L,ret.size());
		return 1;
	case 4: {
		auto idx{luaL_checkinteger(L,2)};
		if (idx<0 || idx>=ret.size()) { luaL_error(L,"Label array out of bounds %d/%d",idx,ret.size()); return 0; }
		lua_pushinteger(L,ret[idx]);
		return 1;
	}
	default:
		luaL_error(L,"Internal error in ObjByLabel API. Unknown command number: %d/%s\nPlease report!",WTD2N[WTD],WTD.c_str());
	}
	return 0; // Safety! Should never be executed!
}


#define SetObjInt(skey,key) if (ObjKey==skey) {o->key(luaL_checkinteger(L,3)); return 0; }
#define SetObjByte(skey,key) if (ObjKey==skey) {o->key((byte)(luaL_checkinteger(L,3)%256)); return 0; }
#define SetObjString(skey,key) if (ObjKey==skey) {o->key(luaL_checkstring(L,3)); return 0; }
#define SetObjBool(skey,key) if (ObjKey==skey) {o->key(luaL_checkinteger(L,3)>0); return 0; }
	static int API_Kthura_SetObj(lua_State* L) {
		auto
			ObjTag{ Lunatic_CheckString(L,1) },
			ObjKey{ Upper(luaL_checkstring(L,2)) };
		auto
			o{ GetKthuraLayer()->Obj(ObjTag) };
		SetObjString("KIND",SKind);
		SetObjInt("X", x);
		SetObjInt("Y", y);
		SetObjInt("W", w);
		SetObjInt("H", h);
		SetObjInt("INSX", insertx);
		SetObjInt("INSY", inserty);
		SetObjInt("INSERTX", insertx);
		SetObjInt("INSERTY", inserty);
		SetObjInt("SCALEX", scalex);
		SetObjInt("SCALEY", scaley);
		SetObjInt("ROTATE", rotatedeg);
		SetObjInt("ROTATION", rotatedeg);
		SetObjInt("ROTATEDEG", rotatedeg);
		SetObjInt("ROTATEDEGREES", rotatedeg);
		SetObjInt("ROTATERAD", rotaterad);
		SetObjInt("ROTATERADIANS", rotaterad);
		SetObjByte("R", red);
		SetObjByte("G", green);
		SetObjByte("B", blue);
		SetObjByte("ALPHA", alpha);
		SetObjByte("ALPHA255", alpha);
		SetObjByte("RED", red);
		SetObjByte("GREEN", green);
		SetObjByte("BLUE", blue);
		SetObjInt("ANIMSPEED", animspeed);
		SetObjInt("DOMINANCE", dominance);
		SetObjInt("BLEND", blend);
		SetObjString("TEXTURE", texture);
		SetObjString("TAG", Tag);
		SetObjString("LABELS", labels);
		SetObjBool("IMPASSIBLE", impassible);
		SetObjBool("BLOCKED", impassible);
		SetObjBool("BLOCK", impassible);
		SetObjBool("FORCEPASSIBLE", forcepassible);
		SetObjInt("ANIMFRAME", animframe);
		SetObjInt("FRAME", animframe);
		SetObjBool("VISIBLE", visible);
		SetObjBool("NOTINMOTIONTHEN0", NotInMotionThen0);
		SetObjBool("NOTMOVINGTHEN0", NotInMotionThen0);
		// Actor only
		SetObjString("WIND", Wind);
		Crash("(Set) Unknown object field: " + ObjKey);
		return 0;
	}

#define GetObjInt(skey,key) if (ObjKey==skey) { lua_pushinteger(L,o->key()); return 1; }
#define GetObjByte(skey,key) if (ObjKey==skey) { lua_pushinteger(L,o->key()); return 1; }
#define GetObjString(skey,key) if (ObjKey==skey) {Lunatic_PushString(L,o->key()); return 1; }
#define GetObjBool(skey,key) if (ObjKey==skey) { lua_pushboolean(L,o->key()); return 1; }

	static int API_Kthura_GetObj(lua_State* L) {
		auto
			ObjTag{ Lunatic_CheckString(L,1) },
			ObjKey{ Upper(luaL_checkstring(L,2)) };
		auto
			o{ GetKthuraLayer()->Obj(ObjTag) };
		// Method

		// Object
		GetObjInt("ID",ID);
		GetObjString("KIND",SKind);
		GetObjInt("X", x);
		GetObjInt("Y", y);
		GetObjInt("W", w);
		GetObjInt("H", h);
		GetObjInt("INSX", insertx);
		GetObjInt("INSY", inserty);
		GetObjInt("INSERTX", insertx);
		GetObjInt("INSERTY", inserty);
		GetObjInt("SCALEX", scalex);
		GetObjInt("SCALEY", scaley);
		GetObjInt("ROTATE", rotatedeg);
		GetObjInt("ROTATION", rotatedeg);
		GetObjInt("ROTATEDEG", rotatedeg);
		GetObjInt("ROTATEDEGREES", rotatedeg);
		GetObjInt("ROTATERAD", rotaterad);
		GetObjInt("ROTATERADIANS", rotaterad);
		GetObjByte("R", red);
		GetObjByte("G", green);
		GetObjByte("B", blue);
		GetObjByte("RED", red);
		GetObjByte("GREEN", green);
		GetObjByte("BLUE", blue);
		GetObjByte("ALPHA", alpha);
		GetObjByte("ALPHA255", alpha);
		GetObjInt("ANIMSPEED", animspeed);
		GetObjInt("DOMINANCE", dominance);
		GetObjInt("BLEND", blend);
		GetObjString("TEXTURE", texture);
		GetObjString("TAG", Tag);
		GetObjString("LABELS", labels);
		GetObjBool("IMPASSIBLE", impassible);
		GetObjBool("BLOCKED", impassible);
		GetObjBool("BLOCK", impassible);
		GetObjBool("FORCEPASSIBLE", forcepassible);
		GetObjInt("ANIMFRAME", animframe);
		GetObjInt("FRAME", animframe);
		GetObjBool("VISIBLE", visible);
		GetObjBool("WALKING", Walking); // Read-Only
		GetObjString("KIND", SKind); // Read-Only
		GetObjBool("NOTINMOTIONTHEN0", NotInMotionThen0);
		GetObjBool("NOTMOVINGTHEN0", NotInMotionThen0);
		GetObjBool("MOVING",Moving);
		// Actor only
		GetObjString("WIND", Wind);
		Crash("(Get) Unknown object field: " + ObjKey);
		return 0;
	}

	static int API_Kthura_HSV(lua_State* L) {
		auto Tag{ Lunatic_CheckString(L,1) };
		auto o{ GetKthuraLayer()->Obj(Tag) };
		hsv _hsv{ luaL_checknumber(L,2),luaL_checknumber(L,3) ,luaL_checknumber(L,4) };
		rgb _rgb = hsv2rgb(_hsv);
		byte r{ (byte)floor(_rgb.r * 255) };
		byte g{ (byte)floor(_rgb.g * 255) };
		byte b{ (byte)floor(_rgb.b * 255) };
		o->r(r);
		o->g(g);
		o->b(b);
		return 0;
	}

	static int API_Kthura_WalkTo(lua_State* L) {
		auto Tag{ Lunatic_CheckString(L,1) };
		auto o{ GetKthuraLayer()->Obj(Tag) };
		auto n{ lua_gettop(L) }, t{ lua_type(L,2) };
		auto errtype = std::string("");
		// Who said function overloading was not possible in Lua? ;)
		switch (t) {
		case LUA_TSTRING:
			o->WalkTo(luaL_checkstring(L, 2));
			return 0;
		case LUA_TNUMBER:
			if (t == 2)
				o->WalkTo(GetKthuraLayer()->Obj(luaL_checkinteger(L, 2)));
			else
				o->WalkTo(luaL_checkinteger(L, 2), luaL_checkinteger(L, 3));
			return 0;
		case LUA_TBOOLEAN:
			errtype = "boolean";
			break;
		case LUA_TTABLE:
			errtype = "table";
			break;
		case LUA_TTHREAD:
			errtype = "thread";
			break;
		case LUA_TFUNCTION:
			errtype = "function";
			break;
		case LUA_TNIL:
			errtype = "nil";
			break;
		case LUA_TLIGHTUSERDATA:
			errtype = "userdata";
			break;
		default:
			errtype = TrSPrintF("Unknown type (%d)");
			break;
		}
		Crash("Illegal \"WalkTo\" call. Type '" + errtype + "' is not allowed to define a target spot!");
		return 0;
	}

	static int API_Kthura_HasObj(lua_State* L) {
		auto n{ lua_gettop(L) }, t{ lua_type(L,1) };
		auto errtype = std::string("");
		// Who said function overloading was not possible in Lua? ;)
		switch (t) {
		case LUA_TSTRING:
			lua_pushboolean(L, GetKthuraLayer()->HasTag(luaL_checkstring(L, 1)));
			return 1;
		case LUA_TNUMBER:
			lua_pushboolean(L, GetKthuraLayer()->HasID(luaL_checkinteger(L, 1)));
			return 1;
		case LUA_TBOOLEAN:
			errtype = "boolean";
			break;
		case LUA_TTABLE:
			errtype = "table";
			break;
		case LUA_TTHREAD:
			errtype = "thread";
			break;
		case LUA_TFUNCTION:
			errtype = "function";
			break;
		case LUA_TNIL:
			errtype = "nil";
			break;
		case LUA_TLIGHTUSERDATA:
			errtype = "userdata";
			break;
		default:
			errtype = TrSPrintF("Unknown type (%d)");
			break;
		}
		Crash("Illegal \"HasObj\" call. Type '" + errtype + "' is not allowed to define the identification of an object");
		return 0;
	}

	static int API_Kthura_MoveTo(lua_State* L) {
		auto Tag{ Lunatic_CheckString(L,1) };
		auto o{ GetKthuraLayer()->Obj(Tag) };
		auto n{ lua_gettop(L) }, t{ lua_type(L,2) };
		auto errtype = std::string("");
		// Who said function overloading was not possible in Lua? ;)
		switch (t) {
		case LUA_TSTRING:
			o->MoveTo(luaL_checkstring(L, 2));
			return 0;
		case LUA_TNUMBER:
			if (t == 2)
				o->MoveTo(GetKthuraLayer()->Obj(luaL_checkinteger(L, 2)));
			else
				o->MoveTo(luaL_checkinteger(L, 2), luaL_checkinteger(L, 3));
			return 0;
		case LUA_TBOOLEAN:
			errtype = "boolean";
			break;
		case LUA_TTABLE:
			errtype = "table";
			break;
		case LUA_TTHREAD:
			errtype = "thread";
			break;
		case LUA_TFUNCTION:
			errtype = "function";
			break;
		case LUA_TNIL:
			errtype = "nil";
			break;
		case LUA_TLIGHTUSERDATA:
			errtype = "userdata";
			break;
		default:
			errtype = TrSPrintF("Unknown type (%d)");
			break;
		}
		Crash("Illegal \"MoveTo\" call. Type '" + errtype + "' is not allowed to define a target spot!");
		return 0;
	}

	static int API_Kthura_Draw(lua_State* L) {
		auto
			ScrollX{ luaL_optinteger(L,1,0) },
			ScrollY{ luaL_optinteger(L,2,0) };
		SCI_KthuraDraw->DrawLayer(GetKthuraLayer(), (int)ScrollX, (int)ScrollY);
		return 0;
	}

	static int API_Kthura_Kill(lua_State* L) {
		auto t{ lua_type(L,1) };
		switch (t) {
		case LUA_TSTRING:
			GetKthuraLayer()->Kill(luaL_checkstring(L, 1));
			return 0;
		case LUA_TNUMBER:
			GetKthuraLayer()->Kill(GetKthuraLayer()->Obj(luaL_checkinteger(L, 1)));
			return 0;
		default:
			Crash("Invalid input for KILL. String for a tag or an integer for an ID expected!");
			return 0;
		}
	}


	static int API_Kthura_Spawn(lua_State* L) {
		auto Tag{ Lunatic_CheckString(L,1) };
		//auto o{ GetKthuraLayer()->Obj(Tag) };
		auto n{ lua_gettop(L) }, t{ lua_type(L,2) };
		auto errtype = std::string("");
		// Who said function overloading was not possible in Lua? ;)
		switch (t) {
		case LUA_TSTRING: {
			auto Spot{ Lunatic_CheckString(L,2) };
			if (!GetKthuraLayer()->HasTag(Spot)) {
				printf("Spot failure. Remapping tags and trying it again!\n");
				GetKthuraLayer()->RemapTags();
				if (!GetKthuraLayer()->HasTag(Spot)) {
					Crash("Kthura Layer '" + PickedLayer() + "' has no spot called '" + Spot + "'");
					return 0;
				}
			}
			GetKthuraLayer()->Spawn(Spot)->Tag(Tag);
			GetKthuraLayer()->RemapTags();
		}
						return 0;
		case LUA_TNUMBER:
			if (n == 2) {
				auto o{ GetKthuraLayer()->Obj(luaL_checkinteger(L, 2)) };
				GetKthuraLayer()->Spawn(o->x(), o->y())->Tag(Tag);
			} else
				GetKthuraLayer()->Spawn((int)luaL_checkinteger(L, 2), (int)luaL_checkinteger(L, 3))->Tag(Tag);
			GetKthuraLayer()->RemapTags();
			return 0;
		case LUA_TBOOLEAN:
			errtype = "boolean";
			break;
		case LUA_TTABLE:
			errtype = "table";
			break;
		case LUA_TTHREAD:
			errtype = "thread";
			break;
		case LUA_TFUNCTION:
			errtype = "function";
			break;
		case LUA_TNIL:
			errtype = "nil";
			break;
		case LUA_TLIGHTUSERDATA:
			errtype = "userdata";
			break;
		default:
			errtype = TrSPrintF("Unknown type (%d)");
			break;
		}
		Crash("Illegal \"Spawn\" call. Type '" + errtype + "' is not allowed to define a target spot!");
		return 0;
	}

	static int API_Kthura_SetMeta(lua_State* L) {
		auto
			Key{ Lunatic_CheckString(L,1) },
			Value{ Lunatic_CheckString(L,2) };
		(*GetKthura()->MetaData)[Key] = Value;
		return 0;
	}

	static int API_Kthura_GetMeta(lua_State* L) {
		auto
			Key{ Lunatic_CheckString(L,1) };
		Lunatic_PushString(L, (*GetKthura()->MetaData)[Key]);
		return 1;
	}

	static int API_Kthura_InObj(lua_State* L) {
		auto t{ lua_type(L,1) };
		KthuraObject* o{ nullptr };
		switch (t) {
		case LUA_TNUMBER:
			o = GetKthuraLayer()->Obj(luaL_checkinteger(L, 1));
			break;
		case LUA_TSTRING:
			o = GetKthuraLayer()->Obj(luaL_checkstring(L, 1));
			break;
		default:
			Crash("Illegal object identification!");
			break;
		}
		auto
			x{ luaL_checkinteger(L,2) },
			y{ luaL_checkinteger(L,3) };
		lua_pushboolean(L, InKthuraObject(o, x, y));
		return 1;
	}

	static int API_Kthura_Walking(lua_State* L) {
		auto t{ lua_type(L,1) };
		KthuraObject* o{ nullptr };
		switch (t) {
		case LUA_TNUMBER:
			o = GetKthuraLayer()->Obj(luaL_checkinteger(L, 1));
			break;
		case LUA_TSTRING:
			o = GetKthuraLayer()->Obj(luaL_checkstring(L, 1));
			break;
		default:
			Crash("Illegal object identification!");
			break;
		}
		lua_pushboolean(L, o->Kind() == KthuraKind::Actor && o->Walking());
		return 1;
	}

	static int API_Kthura_Moving(lua_State* L) {
		auto t{ lua_type(L,1) };
		KthuraObject* o{ nullptr };
		switch (t) {
		case LUA_TNUMBER:
			o = GetKthuraLayer()->Obj(luaL_checkinteger(L, 1));
			break;
		case LUA_TSTRING:
			o = GetKthuraLayer()->Obj(luaL_checkstring(L, 1));
			break;
		default:
			Crash("Illegal object identification!");
			break;
		}
		lua_pushboolean(L, o->Kind() == KthuraKind::Actor && o->Moving());
		return 1;
	}

	static int API_Kthura_StopWalking(lua_State* L) {
		auto t{ lua_type(L,1) };
		KthuraObject* o{ nullptr };
		switch (t) {
		case LUA_TNUMBER:
			o = GetKthuraLayer()->Obj(luaL_checkinteger(L, 1));
			break;
		case LUA_TSTRING:
			o = GetKthuraLayer()->Obj(luaL_checkstring(L, 1));
			break;
		default:
			Crash("Illegal object identification!");
			break;
		}
		o->StopWalking();
		return 0;
	}

	static int API_Kthura_StopMoving(lua_State* L) {
		auto t{ lua_type(L,1) };
		KthuraObject* o{ nullptr };
		switch (t) {
		case LUA_TNUMBER:
			o = GetKthuraLayer()->Obj(luaL_checkinteger(L, 1));
			break;
		case LUA_TSTRING:
			o = GetKthuraLayer()->Obj(luaL_checkstring(L, 1));
			break;
		default:
			Crash("Illegal object identification!");
			break;
		}
		o->StopMoving();
		return 0;
	}


	static int API_Kthura_Block(lua_State* L) {
		lua_pushboolean(L, GetKthuraLayer()->Block((int)luaL_checkinteger(L, 1), (int)luaL_checkinteger(L, 2)));
		return 1;
	}
    static int API_Kthura_BlockSizes(lua_State* L) {
        auto Lay{GetKthuraLayer()};
        lua_pushinteger(L,Lay->BlockWidth());
        lua_pushinteger(L,Lay->BlockHeight());
        return 2;
    }

	static int API_Kthura_Remap(lua_State* L) {
		switch (luaL_optinteger(L, 1, 0)) {
		case 0:
			GetKthuraLayer()->TotalRemap(); break;
		case 1:
			GetKthuraLayer()->RemapDominance(); break;
		case 2:
			GetKthuraLayer()->RemapTags(); break;
		case 3:
			GetKthuraLayer()->RemapLabels(); break;
		case 4:
			GetKthuraLayer()->BuildBlockmap(); break;
		default:
			luaL_error(L, "Unknown remap instruction: %d", luaL_optinteger(L, 1, 0));
			break;
		}
		return 0;
	}

	static int API_Kthura_HideByLabel(lua_State* L) {
		GetKthuraLayer()->HideByLabel(luaL_checkstring(L, 1));
		return 0;
	}
	static int API_Kthura_HideButLabel(lua_State* L) {
		GetKthuraLayer()->HideButLabel(luaL_checkstring(L, 1));
		return 0;
	}
	static int API_Kthura_ShowButLabel(lua_State* L) {
		GetKthuraLayer()->ShowButLabel(luaL_checkstring(L, 1));
		return 0;
	}

	static int API_Kthura_ShowByLabel(lua_State* L) {
		GetKthuraLayer()->ShowByLabel(luaL_checkstring(L, 1));
		return 0;
	}
	static int API_Kthura_ObjDataSet(lua_State* L) {
		auto o{ GetKthuraLayer()->Obj(luaL_checkstring(L, 1)) };
		o->data(luaL_checkstring(L, 2), luaL_checkstring(L, 3));
		return 0;
	}
	static int API_Kthura_ObjDataGet(lua_State* L) {
		auto o{ GetKthuraLayer()->Obj(luaL_checkstring(L, 1)) };
		Lunatic_PushString(L, o->data(luaL_checkstring(L, 2)));
		return 1;
	}
	static int API_Kthura_CreateObject(lua_State* L) {
		auto layer{ GetKthuraLayer() };
		auto newobj{ layer->NewObject(Lunatic_CheckString(L,1)) };
		layer->RemapID();
		lua_pushinteger(L, newobj->ID());
		return 1;
	}
	static int API_Kthura_TagList(lua_State* L) {
		static std::vector<String> Tags{};
		auto i{ luaL_optinteger(L,1,-1) };
		if (i < 0) {
			Tags.clear();
			auto layer{ GetKthuraLayer() };
			layer->Tags(&Tags);
			lua_pushinteger(L,Tags.size());
			return 1;
		}
		if (i >= Tags.size()) { Crash("TagList out of bounds!", TrSPrintF("%d/%d", i, Tags.size())); return 0; }
		Lunatic_PushString(L, Tags[i]);
		return 1;
	}
	static int API_Kthura_LayerList(lua_State* L) {
		static std::vector<String> LayList{};
		auto todo{ luaL_checkinteger(L,1) };
		auto kmap{ GetKthura() };
		switch (todo) {
		case 0:
			LayList = *kmap->Layers(); // Copying all contents is safer at this point!
			lua_pushinteger(L, LayList.size());
			return 1;
		case 1: {
			auto idx{ luaL_checkinteger(L,2) };
			if (idx < 0 && idx >= LayList.size()) { luaL_error(L, "Layerlist index (%d) out of bounds (%d)", idx, LayList.size()); return 0; }
			Lunatic_PushString(L, LayList[idx]);
			return 1;
		}
		case 2:
			lua_pushinteger(L, LayList.size());
			return 1;
		}
        luaL_error(L,"Unknown todo tag for LayerList (%d)",todo);
        return 0;
	}
	static int API_Kthura_SetAutoRemap(lua_State* L) {
		auto kth{ GetKthura() };
		auto val{ Lunatic_CheckBoolean(L,1) };
		auto lay{ Lunatic_OptString(L,2,"") };
		lay == "" ?
			kth->AutoRemap(val) :
			kth->Layer(lay)->AutoRemap(val);
		return 0;
	}
	static int API_Kthura_GetAutoRemap(lua_State* L) {
		lua_pushboolean(L, GetKthuraLayer()->AutoRemap());
		return 1;
	}
	static int API_Kthura_AnyThingMoving(lua_State* L) {
		auto lay{ GetKthuraLayer() };
		auto chk{ luaL_optinteger(L,1,0) };
		auto ret{ false };
		for (auto o = lay->FirstObject(); o; o = o->Next()) {
			if (o->Kind()==KthuraKind::Actor)
				ret = (chk == 0 ? o->Moving() : o->Walking());
			if (ret) break;
		}
		lua_pushboolean(L, ret);
		return 1;
	}

	static int API_Kthura_ShowByZone(lua_State*L) {
		auto lay{GetKthuraLayer()};
		auto tag{Lunatic_CheckString(L,1)};
		auto outside{Lunatic_CheckBoolean(L,2)};

		lay->ShowByZone(tag,outside);

		return 0;
	}

	static int API_Kthura_HideByZone(lua_State*L) {
		auto lay{GetKthuraLayer()};
		auto tag{Lunatic_CheckString(L,1)};
		auto outside(Lunatic_CheckBoolean(L,2));
		lay->HideByZone(tag,outside);
		return 0;
	}

	static int API_Kthura_VisibilityAll(lua_State*L) {
		auto lay{GetKthuraLayer()};
		auto v{Lunatic_CheckBoolean(L,1)};
		if (!lay) { luaL_error(L,"Kthura.VisAll(%s): No layer available",lboolstring(v).c_str()); return 0; }
		lay->VisibilityAll(v);
		return 0;
	}

	static int API_Kthura_ObjSize(lua_State*L) {
	auto t{ lua_type(L,1) };
		KthuraObject* o{ nullptr };
		switch (t) {
		case LUA_TNUMBER:
			o = GetKthuraLayer()->Obj(luaL_checkinteger(L, 1));
			break;
		case LUA_TSTRING:
			o = GetKthuraLayer()->Obj(luaL_checkstring(L, 1));
			break;
		default:
			Crash("OnjSize: Illegal object identification!");
			break;
		}
        switch(o->Kind()){
        case KthuraKind::TiledArea:
        case KthuraKind::StretchedArea:
        case KthuraKind::Rect:
        case KthuraKind::Zone:
            lua_pushinteger(L,o->x());
            lua_pushinteger(L,o->y());
            lua_pushinteger(L,o->w());
            lua_pushinteger(L,o->h());
            return 4;

        case KthuraKind::Picture:
        case KthuraKind::Obstacle: {
            auto osz{SCI_KthuraDraw->_ObstacleSize(o)};
            lua_pushinteger(L,osz.x);
            lua_pushinteger(L,osz.y);
            lua_pushinteger(L,osz.w);
            lua_pushinteger(L,osz.h);
            return 4;}
        case KthuraKind::Pivot:
        case KthuraKind::Exit:
            lua_pushinteger(L,o->x()-4);
            lua_pushinteger(L,o->y()-4);
            lua_pushinteger(L,8);
            lua_pushinteger(L,8);
            return 4;
        default:
            lua_pushinteger(L,0);
            lua_pushinteger(L,0);
            lua_pushinteger(L,0);
            lua_pushinteger(L,0);
            return 4;
        }
    }

	static int API_Kthura_AllObj(lua_State*L){
		static std::vector<int> AOL{};
		auto Want{Upper(Lunatic_CheckString(L,1))};
		if (Want=="RESET") {
			AOL.clear();
			auto Lay{GetKthuraLayer()};
			for(auto o=Lay->FirstObject();o;o=o->Next()) AOL.push_back(o->ID());
			lua_pushinteger(L,AOL.size());
			return 1;
		}
		if (Want=="SIZE") {
			lua_pushinteger(L,AOL.size());
			return 1;
		}
		if (Want=="GET") {
			auto idx{luaL_checkinteger(L,2)};
			if (idx<0 || idx>=AOL.size()) {
				luaL_error(L,"Kthura Object List Out of Bounds (%d/%d)",idx,AOL.size());
				return 0;
			}
			lua_pushinteger(L,AOL[idx]);
			return 1;
		}
        return 0;
	}

	static int API_SetScriptLoadCallBack(lua_State*L) {
		ScriptLoadCallBack.State = luaL_checkstring(L,1);
		ScriptLoadCallBack.Function = luaL_checkstring(L,2);
		return 0;
	}

    static int API_ReTex(lua_State *L) {
        auto strinput{luaL_checkstring(L,1)};
        auto rfile{Lunatic_OptBoolean(L,2,false)};
        if (rfile) {
            auto l{JCR6::JCR6_Dir(strinput,luaL_optstring(L,3,""))};
            Kthura_ReTex(l);
        } else {
            auto l{GetFromReg(strinput)};
            Kthura_ReTex(l);
        }
        return 0;
    }

    static int API_Kthura_GetConfig(lua_State *L) {
        auto k{GetKthura()};
        auto cat{luaL_checkstring(L,1)};
        auto key{luaL_checkstring(L,2)};
        Lunatic_PushString(L,k->Option(cat,key));
        return 1;
    }

    static int API_Kthura_SetConfig(lua_State *L) {
        auto k{GetKthura()};
        auto cat{luaL_checkstring(L,1)};
        auto key{luaL_checkstring(L,2)};
        auto val(luaL_checkstring(L,3));
        k->Option(cat,key,val);
        return 0;
    }

    static int API_Kthura_UsedTextures(lua_State*L) {
        auto k{GetKthura()};
        auto l{k->Layers()};
        unsigned int cnt{0};
        std::string result{"-- Used Textures --\nreturn { "};
        std::map<std::string,std::string> UT;
        for(auto&lay:*l){
            auto layer{k->Layer(lay)};
            for(auto o=layer->FirstObject();o;o=o->Next()) {
                if (o->texture()!="") {
                    UT[Upper(o->texture())] = o->texture();
                }
            }
        }
        for(auto&ti:UT) {
            result+=cnt++?",\n\t":"\n\t";
            result+="[\"";
            result+=ti.first;
            result+="\"] = \"";
            result+=ti.second;
            result+="\"";
        }
        result+="\n}\n";
        Lunatic_PushString(L,result);
        return 1;
    }

    static int API_Kthura_AllowDraw(lua_State *L) {
        static std::map<std::string,KthuraKind> KKM {
            {"TILEDAREA",KthuraKind::TiledArea},
            {"TILED",KthuraKind::TiledArea},
            {"STRETCHED",KthuraKind::StretchedArea},
            {"STRETCHEDAREA",KthuraKind::StretchedArea},
            {"ACTOR",KthuraKind::Actor},
            {"CUSTOM",KthuraKind::Custom},
            {"EXIT",KthuraKind::Exit},
            {"OBSTACLE",KthuraKind::Obstacle},
            {"PICTURE",KthuraKind::Picture},
            {"RECT",KthuraKind::Rect},
            {"ZONE",KthuraKind::Zone},
            {"PIVOT",KthuraKind::Pivot},
            {"UNKNOWN",KthuraKind::Unknown}
        };
        auto AKind{Upper(luaL_checkstring(L,1))};
        if (AKind=="GET") {
            auto GKind{Upper(luaL_checkstring(L,2))};
            if (GKind[0]=='$') GKind="CUSTOM";
            if (!KKM.count(GKind)) { luaL_error(L,"Cannot acquire kind: %s",GKind.c_str()); return 0; }
            lua_pushboolean(L,SCI_KthuraDraw->AllowDraw[KKM[GKind]]);
            return 1;
        }
        if (AKind[0]=='$') AKind="CUSTOM";
        if (!KKM.count(AKind)) { luaL_error(L,"Cannot set kind: %s",AKind.c_str()); return 0; }
        SCI_KthuraDraw->AllowDraw[KKM[AKind]] = Lunatic_CheckBoolean(L,2);
        return 0;
    }

    static int API_Kthura_Font(lua_State* L){
        TQSGKthuraFont(Fnt(luaL_checkstring(L,1)));
        return 0;
    }

    static int API_Kthura_Next(lua_State* L) {
        auto kl{GetKthuraLayer()};
        auto t{luaL_checkinteger(L,1)};
        KthuraObject* KO{nullptr};
        switch (t){
        case 0:
            KO=kl->FirstObject();
            if (!KO) return 0;
            lua_pushinteger(L,KO->ID());
            return 1;
        case 1: KO=kl->Obj(luaL_checkstring(L,2)); break;
        case 2: KO=kl->Obj(luaL_checkinteger(L,2)); break;
        default: luaL_error(L,"Unknown command number for Kthura::Next -> %d",t); return 0;
        }
        auto NO{KO->Next()};
        auto back2first{Lunatic_OptBoolean(L,3,true)};
        if ((!NO) && back2first) NO=kl->FirstObject();
        if (NO) {
            lua_pushinteger(L,NO->ID());
            return 1;
        }
        return 0;
    }

    enum class AST{Native,Compiled,Perlientje,XML};
    static int API_Kthura_Save(lua_State*L) {
        auto T{(AST)luaL_checkinteger(L,1)};
        auto
            File{Lunatic_CheckString(L,2)},
            Prefix{Lunatic_OptString(L,3,"")},
            Storage{Lunatic_OptString(L,4,"Store")},
            Author{Lunatic_OptString(L,5,"")},
            Notes{Lunatic_OptString(L,6,"")};
        auto
            noconfig{Lunatic_OptBoolean(L,7,false)};
        auto km{GetKthura()};
        Storage = Storage==""?"Store":Storage;
        switch(T) {
        case AST::Native:
            Kthura_Save(km,File,Prefix,Storage,Author,Notes);
            break;
        case AST::Compiled: {
            auto Old{CompileStorage};
            CompileStorage=Storage;
            CompileAuthor=Author;
            CompileNotes=Notes;
            Slyvina::Kthura::Compile(km,File,Prefix);
            CompileStorage=Old;
        } break;
        case AST::Perlientje:
            Slyvina::Kthura::SavePerlientje(km,File,noconfig);
            break;
        case AST::XML:
            Slyvina::Kthura::Kthura_Export_XML(km,File);
            break;
        default:
            luaL_error(L,"Unknown Kthura Save Kind: %04d",(int)T);
            break;
        }
        return 0;
    }

    static int API_Kthura_CreateLayer(lua_State*L) {
        auto kthmap{GetKthura()};
        auto newLay{luaL_checkstring(L,1)};
        if (kthmap->HasLayer(newLay)) {luaL_error(L,"Trying to create a dupe layer: %s",newLay); return 0; }
        kthmap->NewLayer(newLay);
        return 0;
    }

    static int API_Kthura_HasLayer(lua_State*L) {
        auto kthmap{GetKthura()};
        auto chkLay{luaL_checkstring(L,1)};
        lua_pushboolean(L,kthmap->HasLayer(chkLay));
        return 1;
    }




	void Init_API_Kthura() {
		std::map<std::string, lua_CFunction>IAPI{
			{ "Load", API_Kthura_Load },
            { "LoadReal",API_Kthura_LoadReal },
			{ "Pick",API_Kthura_Pick },
			{ "PickLayer",API_Kthura_PickLayer },
			{ "CurrentMap",API_Kthura_CurrentMap },
			{ "CurrentLayer",API_Kthura_CurrentLayer },
			{ "SetObj",API_Kthura_SetObj },
			{ "GetObj",API_Kthura_GetObj },
			{ "ColorObjHSV",API_Kthura_HSV },
			{ "WalkTo", API_Kthura_WalkTo },
			{ "MoveTo",API_Kthura_MoveTo },
			{ "Draw",API_Kthura_Draw },
			{ "Kill",API_Kthura_Kill },
			{ "Spawn",API_Kthura_Spawn },
			{ "GetMeta",API_Kthura_GetMeta },
			{ "SetMeta",API_Kthura_SetMeta },
			{ "HasObj",API_Kthura_HasObj },
			{ "LastLoadedMap",API_Kthura_LoadedMap },
			{ "InObj",API_Kthura_InObj },
			{ "Walking",API_Kthura_Walking },
			{ "Moving",API_Kthura_Moving },
			{ "Block",API_Kthura_Block },
			{ "StopWalking",API_Kthura_StopWalking },
			{ "StopMoving",API_Kthura_StopMoving },
			{ "Remap",API_Kthura_Remap },
			{ "HideByLabel",API_Kthura_HideByLabel },
			{ "ShowByLabel", API_Kthura_ShowByLabel },
			{ "HideButLabel",API_Kthura_HideButLabel },
			{ "ShowButLabel",API_Kthura_ShowButLabel },
			{ "ObjDataGet",API_Kthura_ObjDataGet },
			{ "ObjDataSet",API_Kthura_ObjDataSet },
			{ "NewObj",API_Kthura_CreateObject },
			{ "TagList",API_Kthura_TagList },
			{ "GetLayers",API_Kthura_LayerList },
			{ "SetAutoRemap",API_Kthura_SetAutoRemap },
			{ "GetAutoRemap",API_Kthura_GetAutoRemap },
			{ "AnythingMoving",API_Kthura_AnyThingMoving },
			{ "HideByZone",API_Kthura_HideByZone },
			{ "ShowByZone",API_Kthura_ShowByZone },
			{ "VisAll",API_Kthura_VisibilityAll },
			{ "ObjSize",API_Kthura_ObjSize },
			{ "ColorByLabel",API_Kthura_ColorByLabel },
			{ "TexByLabel",API_Kthura_TexByLabel },
			{ "AllObj",API_Kthura_AllObj },
			{ "ObjByLabel",API_Kthura_ObjByLabel },
            { "ScriptLoadCallBack",API_SetScriptLoadCallBack },
            { "ReTex",API_ReTex },
            { "SetConfig",API_Kthura_SetConfig },
            { "GetConfig",API_Kthura_GetConfig },
            { "UsedTextures",API_Kthura_UsedTextures },
            { "AllowDraw",API_Kthura_AllowDraw },
            { "Font",API_Kthura_Font },
            { "BlockSizes",API_Kthura_BlockSizes },
            { "NextObject",API_Kthura_Next },
            { "Save", API_Kthura_Save },
            { "CreateLayer",API_Kthura_CreateLayer },
            { "HasLayer", API_Kthura_HasLayer }
		};

		InstallAPI("Kthura", IAPI);
	}
}
