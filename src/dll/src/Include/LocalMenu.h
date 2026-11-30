#pragma once

namespace Nilesoft::Shell
{
	template<typename Selection>
	const auto &local_menu_search_directory(const Selection &selection)
	{
		if(!selection.Background && selection.Items.size() == 1)
		{
			auto item = selection.Items.front();
			if(item && item->IsDirectory())
				return item->Path;
		}
		return selection.Directory;
	}
}
