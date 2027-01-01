// A heap in an array, for the records and the strings of a page: the script gives EXHEAP_SIZE

#if defined _exheap_included
	#endinput
#endif
#define _exheap_included

const BLOCK_FREE = 0x80000000; // in the cell before each block, with its size
const BLOCK_SIZE = 0x7fffffff;

new g_exheap[EXHEAP_SIZE];

// One free block
/* @line 26 */
stock exheap_init()
{
	g_exheap[0] = BLOCK_FREE | (EXHEAP_SIZE - 1);
}

/* @line 33 */
stock exheap_dump()
{
	new pos;
	new used_count, free_count;
	new used_cells, free_cells;

	printf("exheap_dump():\n");
	while(pos < EXHEAP_SIZE) {
		new head = g_exheap[pos];
		if(head & BLOCK_FREE) { // free
			new size = head & BLOCK_SIZE;
			printf("%d: %d cells [%d - %d] unused\n", pos, size, pos + 1, pos + 1 + size - 1);


			assert size > 0;
			pos = pos + (size + 1);

			free_count++;
			free_cells = free_cells + size;
		} else {
			printf("%d: %d cells [%d - %d] allocated\n", pos, head, pos + 1, pos + 1 + head - 1);

			assert head > 0;
			pos = pos + (head + 1);

			used_count++;
			used_cells = used_cells + head;
		}
	}
	printf("\nalloc %d cells (%d blocks), free %d cells (%d blocks)\n", used_cells, used_count, free_cells,
			free_count);
	printf("-----\n");
}

// The first free block that is large enough; joins the free ones on the way
/* @line 71 */
stock exheap_alloc(size)
{
	if(size < 0) {
		printf("exheap_alloc(): size = %d < 0\n", size);
		exheap_dump();
		exit 1;
	}
	if(size >= EXHEAP_SIZE) {
		printf("exheap_alloc(): size = %d > %d\n", size, EXHEAP_SIZE);
		exheap_dump();
		exit 1;
	}

	new pos;
	new last_free = -1;
	while(pos < EXHEAP_SIZE) {
		new head = g_exheap[pos];
		if(head & BLOCK_FREE) {
			new free_size = head & BLOCK_SIZE;
			// Joins it with the one before
			if(last_free >= 0) {
				g_exheap[last_free] = (g_exheap[last_free] & BLOCK_SIZE) + 1 + free_size | BLOCK_FREE;


				pos = last_free;
				last_free = -1;
				continue;
			}
			// Splits it
			if(free_size > size + 1) {
				g_exheap[pos] = size;
				free_size = free_size - (size + 1);
				g_exheap[pos + size + 1] = free_size | BLOCK_FREE;

				return pos + 1;
			}
			if(free_size == size) { // just right
				g_exheap[pos] = size;
				return pos + 1;
			}

			last_free = pos;
			pos = pos + (free_size + 1);
		} else {
			last_free = -1;
			pos = pos + (head + 1);
		}
	}

	printf("exheap_alloc(): not allocated\n");
	exheap_dump();
	exit 1;
	return 0; // never reached
}

// Joins the free blocks that follow
/* @line 129 */
stock exheap_free(ptr)
{
	if(0 == ptr) { return; }

	new pos = ptr - 1;
	new size = g_exheap[pos];
	if(0 != size & BLOCK_FREE) {
		printf("mem:%d not allocated, but you set it free\n", ptr);
		assert 0 == size & BLOCK_FREE;
	}

	for(;;) {
		new next = pos + size + 1;
		if(next < EXHEAP_SIZE) {
			if(g_exheap[next] & BLOCK_FREE) {
				size = size + ((g_exheap[next] & BLOCK_SIZE) + 1);
				continue;
			}
		}
		break;
	}
	g_exheap[pos] = size | BLOCK_FREE;
}

/* @line 157 */
stock exheap_get(ptr, index)
{
	assert 0 != ptr;
	return g_exheap[ptr + index];
}

/* @line 165 */
stock exheap_set(value, ptr, index)
{
	assert 0 != ptr;
	g_exheap[ptr + index] = value;
}

/* @line 173 */
stock exheap_write(src[], ptr, count)
{
	assert 0 != ptr;
	for(new i; i < count; i++) { g_exheap[ptr + i] = src[i]; }
}

/* @line 181 */
stock exheap_read(dest[], ptr, count)
{
	assert 0 != ptr;
	for(new i; i < count; i++) { dest[i] = g_exheap[ptr + i]; }
}

// Gives the length with the final zero
/* @line 191 */
stock exheap_read_string(dest[], ptr, maxlen)
{
	if(0 == ptr) { return 0; }


	if(ptr > EXHEAP_SIZE) { exheap_dump(); }


	new cell[1];
	new length;
	for(new i; i < maxlen; i++) {
		cell[0] = dest[i] = g_exheap[ptr + i];
		for(new j; j < 4; j++) {
			length++;
			if(0 == cell{j}) { return length; }
		}
	}
	return length;
}
