#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <stdbool.h>

typedef struct
{
    unsigned int quantity;
    unsigned int expiration_time;
} Batch;
typedef struct Ingredient
{
    unsigned int total_quantity;
    unsigned int num_batches;
    unsigned int max_batches;
    Batch *batches;
    struct Ingredient *left;
    struct Ingredient *right;
    char name[]; // Allocated with the exact length of the name
} Ingredient;
typedef struct Recipe
{
    Ingredient **ingredient_pointers;
    unsigned int *needed_quantities;
    unsigned int weight;
    unsigned int num_ingredients;
    struct Recipe *left;
    struct Recipe *right;
    char name[]; // Allocated with the exact length of the name
} Recipe;
typedef struct RecipeNode
{
    Recipe *recipe;
    unsigned int quantity;
    unsigned int arrival_time;
    struct RecipeNode *next;
} RecipeNode;
typedef struct RecipeQueue
{
    RecipeNode *front;
    RecipeNode *rear;
} RecipeQueue;

Ingredient *ingredients_total = NULL;             // Binary tree of all ingredients
Recipe *recipes = NULL;                           // Binary tree of all recipes
RecipeQueue order_queue = {NULL, NULL};           // Queue for managing orders
RecipeQueue completed_order_queue = {NULL, NULL}; // Queue for managing completed orders

// Time complexity: O(1), space complexity: O(1)
Ingredient *create_ingredient(char *name)
{
    size_t name_size = strlen(name) + 1;
    Ingredient *new_ingredient = malloc(sizeof(Ingredient) + name_size);
    memcpy(new_ingredient->name, name, name_size);
    new_ingredient->total_quantity = 0;
    new_ingredient->num_batches = 0;
    new_ingredient->max_batches = 2;
    new_ingredient->left = NULL;
    new_ingredient->right = NULL;
    new_ingredient->batches = malloc(new_ingredient->max_batches * sizeof(Batch));
    return new_ingredient;
}
// Time complexity = O(h), space complexity = O(1)
Ingredient *find_or_add_ingredient(Ingredient **root, char *name)
{
    Ingredient **current = root;
    int cmp;
    while (*current != NULL)
    {
        cmp = strcmp(name, (*current)->name);
        if (cmp == 0)
            return *current; // Ingredient found
        current = (cmp < 0) ? &(*current)->left : &(*current)->right;
    }
    // Create new ingredient if not found
    *current = create_ingredient(name);
    return *current;
}
// Time complexity = O(n), space complexity = O(1)
void insert_sorted(Ingredient **ingredients, unsigned int *quantities, unsigned int num_ingredients, Ingredient *ingredient, unsigned int quantity)
{
    int left = 0, right = num_ingredients - 1, mid;
    while (left <= right)
    {
        mid = (left + right) / 2;
        if (quantities[mid] < quantity)
            right = mid - 1;
        else
            left = mid + 1;
    }
    for (int i = num_ingredients - 1; i >= left; i--)
    {
        ingredients[i + 1] = ingredients[i];
        quantities[i + 1] = quantities[i];
    }
    ingredients[left] = ingredient;
    quantities[left] = quantity;
}
// Time complexity = O(h * n), space complexity = O(n)
void aggiungi_ricetta(Recipe **root, char *name, Ingredient **ingredients, unsigned int *quantities, unsigned int num_ingredients)
{
    while (*root != NULL)
    {
        int cmp = strcmp(name, (*root)->name);
        if (cmp < 0)
            root = &((*root)->left);
        else if (cmp > 0)
            root = &((*root)->right);
        else
        {
            puts("ignorato");
            return;
        }
    }
    size_t name_size = strlen(name) + 1;
    *root = malloc(sizeof(Recipe) + name_size);
    memcpy((*root)->name, name, name_size);
    (*root)->ingredient_pointers = malloc(num_ingredients * sizeof(Ingredient *));
    (*root)->needed_quantities = malloc(num_ingredients * sizeof(unsigned int));
    (*root)->num_ingredients = num_ingredients;
    (*root)->weight = 0;
    (*root)->left = NULL;
    (*root)->right = NULL;
    for (unsigned int i = 0; i < num_ingredients; i++)
    {
        insert_sorted((*root)->ingredient_pointers, (*root)->needed_quantities, i, ingredients[i], quantities[i]);
        (*root)->weight += quantities[i];
    }
    puts("aggiunta");
}
// Time complexity = O(h), space complexity = O(1)
Recipe *find_recipe(Recipe *root, char *name)
{
    while (root != NULL)
    {
        int cmp = strcmp(name, root->name);
        if (cmp < 0)
            root = root->left;
        else if (cmp > 0)
            root = root->right;
        else
            return root;
    }
    return NULL;
}
// Time complexity = O(n * h), space complexity = O(n)
void manage_aggiungi_ricetta(char *line)
{
    unsigned int max_ingredients = 15, *quantities = malloc(max_ingredients * sizeof(unsigned int)), num_ingredients = 0, quantity;
    char *token = strtok(line, " "), *name = token;
    Ingredient **ingredients = malloc(max_ingredients * sizeof(Ingredient *));

    while ((token = strtok(NULL, " ")) != NULL)
    {
        if (num_ingredients == max_ingredients)
        {
            max_ingredients++;
            ingredients = realloc(ingredients, max_ingredients * sizeof(Ingredient *));
            quantities = realloc(quantities, max_ingredients * sizeof(unsigned int));
        }
        ingredients[num_ingredients] = find_or_add_ingredient(&ingredients_total, token);
        token = strtok(NULL, " ");
        quantity = atoi(token);
        quantities[num_ingredients] = quantity;
        num_ingredients++;
    }
    aggiungi_ricetta(&recipes, name, ingredients, quantities, num_ingredients);
    free(ingredients);
    free(quantities);
}
// Time complexity = O(n), space complexity = O(1)
void remove_spoiled_batches(Ingredient *ingredient, unsigned int time_elapsed)
{
    unsigned int write_index = 0, total_quantity_reduction = 0, i = 0;
    // Scan batches until expiration_time exceeds time_elapsed
    for (; i < ingredient->num_batches; ++i)
    {
        if (time_elapsed < ingredient->batches[i].expiration_time)
        {
            if (i == 0)
                return; // No expired batches found
            break;      // Stop scanning as soon as we find a non-expired batch
        }
        total_quantity_reduction += ingredient->batches[i].quantity;
    }
    // Adjust total_quantity for expired batches
    ingredient->total_quantity -= total_quantity_reduction;
    // Move non-expired batches and update write_index
    for (; i < ingredient->num_batches; ++i)
    {
        ingredient->batches[write_index] = ingredient->batches[i];
        ++write_index;
    }
    // Update batches
    ingredient->num_batches = write_index;
    if (ingredient->max_batches > write_index + 1)
        ingredient->batches = realloc(ingredient->batches, (ingredient->max_batches = write_index + 1) * sizeof(Batch));
}
// Time complexity = O(n), space complexity = O(h)
void remove_all_spoiled_batches_from_tree(Ingredient *root, unsigned int time_elapsed)
{
    if (root == NULL)
        return;
    remove_all_spoiled_batches_from_tree(root->left, time_elapsed);
    remove_all_spoiled_batches_from_tree(root->right, time_elapsed);
    remove_spoiled_batches(root, time_elapsed);
}
// Time complexity = O(n), space complexity = O(1)
bool can_fulfill_order(Recipe *recipe, unsigned int order_quantity)
{
    for (unsigned int i = 0; i < recipe->num_ingredients; i++)
        if (recipe->ingredient_pointers[i]->total_quantity < (unsigned long long)recipe->needed_quantities[i] * order_quantity)
            return false;
    return true;
}
// Time complexity = O(n * m), space complexity = O(1)
bool can_fulfill_order_after_spoilage(Recipe *recipe, unsigned int order_quantity, unsigned int time_elapsed)
{
    for (unsigned int i = 0; i < recipe->num_ingredients; i++)
        remove_spoiled_batches(recipe->ingredient_pointers[i], time_elapsed);
    return can_fulfill_order(recipe, order_quantity);
}
// Time complexity = O(n * m), space complexity = O(n)
void fulfill_order(Recipe *recipe, unsigned int order_quantity)
{
    Ingredient *ingredient;
    Batch *batches;
    for (unsigned int i = 0, j = 0, new_num_batches = 0, required_quantity, num_ingredients = recipe->num_ingredients; i < num_ingredients; i++, j = 0, new_num_batches = 0)
    {
        required_quantity = recipe->needed_quantities[i] * order_quantity;
        ingredient = recipe->ingredient_pointers[i];
        ingredient->total_quantity -= required_quantity; // Decrement the total quantity of the ingredient
        batches = ingredient->batches;
        if (required_quantity < batches[0].quantity)
        {
            batches[0].quantity -= required_quantity;
            continue;
        }
        for (; j < ingredient->num_batches; j++)
        {
            if (required_quantity <= batches[j].quantity)
            {
                batches[j].quantity -= required_quantity;
                batches[new_num_batches++] = batches[j++];
                break;
            }
            required_quantity -= batches[j].quantity;
        }
        for (; j < ingredient->num_batches; j++)
            batches[new_num_batches++] = batches[j];
        // Update the number of batches and resize if necessary
        ingredient->num_batches = new_num_batches;
        ingredient->batches = realloc(ingredient->batches, (ingredient->max_batches = new_num_batches + 1) * sizeof(Batch));
    }
}
// Time complexity: O(n), space complexity: O(1).
RecipeNode *find_insert_queue_position(RecipeNode *head, RecipeNode *new_node)
{
    RecipeNode *low = NULL;
    unsigned int arrival_time = new_node->arrival_time;
    while (head != NULL && head->arrival_time < arrival_time)
    {
        low = head;
        head = head->next;
    }
    return low;
}
// Time complexity = O(n), space complexity = O(1)
void ordine(Recipe *recipe, unsigned int quantity, unsigned int time_elapsed)
{
    RecipeNode *new_node = malloc(sizeof(RecipeNode));
    new_node->recipe = recipe;
    new_node->quantity = quantity;
    new_node->arrival_time = time_elapsed;
    new_node->next = NULL;
    // Check if the recipe can be fulfilled
    if (can_fulfill_order_after_spoilage(recipe, quantity, time_elapsed))
    {
        fulfill_order(recipe, quantity);
        // Insert into completed_order_queue in the correct position
        RecipeNode *insert_pos = find_insert_queue_position(completed_order_queue.front, new_node);
        if (insert_pos == NULL)
        {
            new_node->next = completed_order_queue.front;
            completed_order_queue.front = new_node;
            if (completed_order_queue.rear == NULL)
                completed_order_queue.rear = new_node;
        }
        else
        {
            new_node->next = insert_pos->next;
            insert_pos->next = new_node;
            if (new_node->next == NULL)
                completed_order_queue.rear = new_node;
        }
    }
    else
    {
        // Add to order_queue if the recipe cannot be fulfilled
        if (order_queue.front == NULL)
            order_queue.front = new_node;
        else
            order_queue.rear->next = new_node;
        order_queue.rear = new_node;
    }
}
// Time complexity = O(h), space complexity = O(1)
void manage_ordine(char *line, unsigned int time_elapsed)
{
    char *recipe_name = strtok(line, " ");
    unsigned int quantity = atoi(strtok(NULL, " "));
    Recipe *recipe = find_recipe(recipes, recipe_name);
    if (recipe == NULL)
    {
        puts("rifiutato");
        return;
    }
    puts("accettato");
    ordine(recipe, quantity, time_elapsed);
}
// Time complexity = O(n), space complexity = O(1)
bool recipe_in_queue(RecipeQueue queue, Recipe *recipe)
{
    RecipeNode *current = queue.front;
    while (current != NULL)
    {
        if (current->recipe == recipe)
            return true;
        current = current->next;
    }
    return false;
}
// Time complexity = O(h), space complexity = O(1)
// Nodes are relinked and never copied, because the orders in the queues point to them
void rimuovi_ricetta(Recipe **link)
{
    Recipe *removed = *link;
    if (removed->left == NULL)
        *link = removed->right;
    else if (removed->right == NULL)
        *link = removed->left;
    else
    {
        // Node has two children, replace it with the minimum node of the right subtree
        Recipe **min_link = &removed->right;
        while ((*min_link)->left != NULL)
            min_link = &(*min_link)->left;
        Recipe *min = *min_link;
        *min_link = min->right;
        min->left = removed->left;
        min->right = removed->right;
        *link = min;
    }
    free(removed->ingredient_pointers);
    free(removed->needed_quantities);
    free(removed);
}
// Time complexity = O(h + n), space complexity = O(1)
void manage_rimuovi_ricetta(char *line)
{
    char *recipe_name = strtok(line, " ");
    Recipe **link = &recipes;
    int cmp;
    while (*link != NULL && (cmp = strcmp(recipe_name, (*link)->name)) != 0)
        link = (cmp < 0) ? &(*link)->left : &(*link)->right;
    if (*link == NULL)
    {
        puts("non presente");
        return;
    }
    if (recipe_in_queue(order_queue, *link) || recipe_in_queue(completed_order_queue, *link))
    {
        puts("ordini in sospeso");
        return;
    }
    rimuovi_ricetta(link);
    puts("rimossa");
}
// Time complexity = O(n), space complexity = O(1)
void free_queue(RecipeNode *root)
{
    while (root != NULL)
    {
        RecipeNode *temp = root;
        root = root->next;
        free(temp);
    }
}
// Time complexity: O(log n), space complexity: O(1)
unsigned int find_insert_index_binary_batch(Batch *batches, unsigned int num_batches, unsigned int expiration_time)
{
    unsigned int low = 0, high = num_batches, mid;
    while (low < high)
    {
        mid = low + ((high - low) >> 1);
        if (batches[mid].expiration_time < expiration_time)
            low = mid + 1;
        else
            high = mid;
    }
    return low;
}
// Time complexity = O(h + n), space complexity = O(1)
void rifornimento(char *name, unsigned int quantity, unsigned int expiration_time)
{
    Ingredient *node = find_or_add_ingredient(&ingredients_total, name);
    unsigned int insert_index = find_insert_index_binary_batch(node->batches, node->num_batches, expiration_time);
    node->total_quantity += quantity;
    if (node->num_batches == node->max_batches)
    {
        node->max_batches++;
        node->batches = realloc(node->batches, node->max_batches * sizeof(Batch));
    }
    memmove(&node->batches[insert_index + 1], &node->batches[insert_index], (node->num_batches - insert_index) * sizeof(Batch));
    node->batches[insert_index].quantity = quantity;
    node->batches[insert_index].expiration_time = expiration_time;
    node->num_batches++;
}
// Time complexity = O(n * (m + log m)), space complexity = O(n)
void manage_rifornimento(char *line, unsigned int time_elapsed)
{
    unsigned int quantity, expiration_time = 0;
    char *token = strtok(line, " "), *token2, *token3, *ingredient_name;
    while (token != NULL)
    {
        token2 = strtok(NULL, " ");
        token3 = strtok(NULL, " ");
        if ((expiration_time = atoi(token3)) > time_elapsed)
        {
            ingredient_name = token;
            quantity = atoi(token2);
            rifornimento(ingredient_name, quantity, expiration_time);
        }
        token = strtok(NULL, " ");
    }
    puts("rifornito");
    // Check completed orders
    RecipeNode *current = order_queue.front;
    RecipeNode *prev = NULL;
    while (current != NULL)
    {
        RecipeNode *next = current->next;
        if (can_fulfill_order(current->recipe, current->quantity))
        {
            fulfill_order(current->recipe, current->quantity);
            // Create a new node for the completed order
            RecipeNode *completed_node = (RecipeNode *)malloc(sizeof(RecipeNode));
            completed_node->recipe = current->recipe;
            completed_node->quantity = current->quantity;
            completed_node->arrival_time = current->arrival_time;
            completed_node->next = NULL;
            // Remove the node from order_queue
            (prev == NULL) ? (order_queue.front = next) : (prev->next = next);

            if (current == order_queue.rear)
                order_queue.rear = prev;
            // Insert the new node into completed_order_queue in the correct position
            RecipeNode *insert_pos = find_insert_queue_position(completed_order_queue.front, completed_node);
            if (insert_pos == NULL)
            {
                completed_node->next = completed_order_queue.front;
                completed_order_queue.front = completed_node;
                if (completed_order_queue.rear == NULL)
                    completed_order_queue.rear = completed_node;
            }
            else
            {
                completed_node->next = insert_pos->next;
                insert_pos->next = completed_node;
                if (completed_node->next == NULL)
                    completed_order_queue.rear = completed_node;
            }
            // Free the memory of the removed node
            free(current);
        }
        else
            prev = current;
        current = next;
    }
}
// Time complexity = O(n), space complexity = O(1)
RecipeNode *find_insert_queue_weight(RecipeNode *head, RecipeNode *new_node)
{
    unsigned int new_weight = new_node->recipe->weight * new_node->quantity;
    unsigned int new_arrival_time = new_node->arrival_time;
    RecipeNode *insert_position = NULL;
    while (head != NULL)
    {
        unsigned int current_weight = head->recipe->weight * head->quantity;
        if (current_weight > new_weight ||
            (current_weight == new_weight && head->arrival_time < new_arrival_time))
        {
            insert_position = head;
            head = head->next;
        }
        else
        {
            break;
        }
    }
    return insert_position;
}
// Time complexity = O(n * (m + log m)), space complexity = O(n)
void manage_courier(unsigned int courier_capacity)
{
    unsigned long long current_load = 0;
    RecipeNode *prev = NULL;
    RecipeNode *current = completed_order_queue.front;
    RecipeNode *temp_courier_queue_front = NULL;
    while (current != NULL)
    {
        unsigned long long order_weight = (unsigned long long)current->recipe->weight * current->quantity;
        // If adding the current order exceeds the courier capacity, break the loop
        if ((current_load += order_weight) > courier_capacity)
            break;
        // Remove the node from completed_order_queue
        RecipeNode *next = current->next;
        if (prev == NULL)
            completed_order_queue.front = next;
        else
            prev->next = next;
        if (current == completed_order_queue.rear)
            completed_order_queue.rear = prev;
        // Insert the node into temp_courier_queue in the correct position
        RecipeNode *insert_pos = find_insert_queue_weight(temp_courier_queue_front, current);
        if (insert_pos == NULL)
        {
            current->next = temp_courier_queue_front;
            temp_courier_queue_front = current;
        }
        else
        {
            current->next = insert_pos->next;
            insert_pos->next = current;
        }
        current = next;
    }

    // The queue is empty also when the first completed order alone exceeds the capacity
    if (temp_courier_queue_front == NULL)
        puts("camioncino vuoto");
    // Print the orders in the temporary courier queue
    RecipeNode *temp_current = temp_courier_queue_front;
    while (temp_current != NULL)
    {
        fprintf(stdout, "%u %s %u\n", temp_current->arrival_time, temp_current->recipe->name, temp_current->quantity);
        temp_current = temp_current->next;
    }
    // Free the temporary courier queue
    free_queue(temp_courier_queue_front);
}
// Time complexity = O(n), space complexity = O(n)
// Skips the rest of the command name, then reads its arguments up to the end of the line
char *read_arguments(unsigned int characters_to_skip)
{
    static char *line = NULL;
    static size_t max_size = 0;
    size_t size = 0;
    int current_character;
    while (characters_to_skip-- > 0)
        getchar_unlocked();
    do
    {
        current_character = getchar_unlocked();
        if (size == max_size)
            line = realloc(line, (max_size += 1000));
        line[size++] = current_character;
    } while (current_character != '\n' && current_character != EOF);
    line[size - 1] = '\0';
    return line;
}
// Time complexity = O(n * (m + log m)), space complexity = O(n)
int main()
{
    unsigned int courier_frequency, courier_capacity, remaining_time, time_elapsed = 0;
    if (scanf("%u %u%*c", &courier_frequency, &courier_capacity) != 2)
        return 1;
    remaining_time = courier_frequency;
    while (getchar_unlocked() != EOF)
    {
        // The third character is enough to tell the commands apart
        getchar_unlocked();
        switch (getchar_unlocked())
        {
        case 'd': // ordine
            manage_ordine(read_arguments(4), time_elapsed);
            break;
        case 'f': // rifornimento
            remove_all_spoiled_batches_from_tree(ingredients_total, time_elapsed);
            manage_rifornimento(read_arguments(10), time_elapsed);
            break;
        case 'g': // aggiungi_ricetta
            manage_aggiungi_ricetta(read_arguments(14));
            break;
        default: // rimuovi_ricetta
            manage_rimuovi_ricetta(read_arguments(13));
            break;
        }
        time_elapsed++;
        remaining_time--;
        if (remaining_time == 0)
        {
            manage_courier(courier_capacity);
            remaining_time = courier_frequency;
        }
    }
    return 0;
}
