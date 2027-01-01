// Lists of cells: links[cell] is the cell that follows, and links[0] begins the list of the free ones

#if defined _ikuneko_link_included
	#endinput
#endif
#define _ikuneko_link_included

const LINK_END = -1;

// All the cells are free
stock init_links(links[], count)
{
	new i;
	for(i = 0; i < count; i++) {
		links[i] = i + 1;
	}
	links[i - 1] = LINK_END;
}

// A free cell, out of the list
stock take_link(links[])
{
	new cell;
	if(links[0] == LINK_END) {
		printf("warning(link): No free cell.\n");
		return LINK_END;
	}
	cell = links[0];
	links[0] = links[cell];
	links[cell] = LINK_END;
	return cell;
}

// Gives back a cell, with those that follow it
stock free_links(first, links[])
{
	links[last_link(first, links)] = links[0];
	links[0] = first;
}

stock next_link(cell, links[])
{
	return cell == LINK_END ? LINK_END : links[cell];
}

stock last_link(first, links[])
{
	new last;
	if(first == LINK_END) return 0;
	for(last = first; LINK_END != links[last];) {
		last = links[last];
	}
	return last;
}

// 0 when the cell is the first, -1 when it is not in the list
stock previous_link(first, cell, links[])
{
	new previous;
	if(first == cell) return 0;
	for(previous = first; links[previous] != cell && LINK_END != links[previous];) {
		previous = links[previous];
	}
	return links[previous] == cell ? previous : -1;
}

stock add_link_first(&first, cell, links[])
{
	links[last_link(cell, links)] = first;
	first = cell;
}

stock add_link_last(&first, cell, links[])
{
	new last;
	if(0 == (last = last_link(first, links))) {
		first = cell; // the list was empty
	} else {
		links[last] = cell;
	}
}

stock remove_link(&first, cell, links[])
{
	new previous;
	if((previous = previous_link(first, cell, links)) == -1) {
		printf("error(link): remove cell isn't included.\n");
		return;
	}
	if(0 == previous) {
		first = links[cell];
	} else {
		links[previous] = links[cell];
	}
	links[cell] = LINK_END;
}
