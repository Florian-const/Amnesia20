/*
 * Copyright © 2009-2020 Frictional Games
 *
 * This file is part of Amnesia: The Dark Descent.
 *
 * Amnesia: The Dark Descent is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.

 * Amnesia: The Dark Descent is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Amnesia: The Dark Descent.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "system/JSON.h"
#include "system/String.h"

namespace hpl {

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PUBLIC METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	tString cJSON::EscapeString(const tString& asText)
	{
		static constexpr char hex[] = "0123456789abcdef";

		tString sResult;
		sResult.reserve(asText.size() + 16);

		for (unsigned char c : asText)
		{
			switch (c)
			{
			case '"':
				sResult += "\\\"";
				break;

			case '\\':
				sResult += "\\\\";
				break;

			case '\b':
				sResult += "\\b";
				break;

			case '\f':
				sResult += "\\f";
				break;

			case '\n':
				sResult += "\\n";
				break;

			case '\r':
				sResult += "\\r";
				break;

			case '\t':
				sResult += "\\t";
				break;

			default:
				if (c < 0x20)
				{
					sResult += "\\u00";
					sResult += hex[c >> 4];
					sResult += hex[c & 0x0f];
				}
				else
				{
					sResult += static_cast<char>(c);
				}
				break;
			}
		}

		return sResult;
	}

	//-----------------------------------------------------------------------

	//////////////////////////////////////////////////////////////////////////
	// PRIVATE METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

};