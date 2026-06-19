toy-hash: main.c
	$(CC) $< -o $@

clean:
	rm toy-hash

.PHONY: toy-hash