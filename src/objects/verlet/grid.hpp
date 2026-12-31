#ifndef VERLET_GRID_HPP
#define VERLET_GRID_HPP

#include <algorithm>
#include <vector>

// A cell for the grid
template <typename T>
class Cell
{
public:
    int index;
    std::vector<T *> objects;

    Cell(int index)
    {
        this->index = index;
    }

    // Get the size of the cell
    int size()
    {
        return this->objects.size();
    }

    // Get an object from the cell
    T *at(int index)
    {
        if (index < 0 || index >= this->size())
        {
            return nullptr;
        }

        return this->objects[index];
    }

    // Push an object into the cell
    void push_back(T *obj)
    {
        this->objects.push_back(obj);
    }

    // Erase an object from the cell
    void erase(int index)
    {
        if (index < 0 || index >= this->size())
        {
            return;
        }

        this->objects.erase(this->objects.begin() + index);
    }

    // Remove an object from the cell
    void remove(T *obj)
    {
        auto position = std::find(this->objects.begin(), this->objects.end(), obj);

        if (position != this->objects.end())
        {
            this->objects.erase(position);
        }
    }

    // Set the objects
    void set(std::vector<T *> objects)
    {
        this->objects = objects;
    }
};

// A grid for the verlet objects.
//
// Only objects in the same cell or in the 8 cells around it are checked for collisions,
// so the cell size must be at least as big as the biggest object's diameter. Twice the
// diameter works well: smaller cells miss collisions, bigger ones check more objects.
template <typename T>
class Grid
{
public:
    int width;
    int height;
    int cell_size;
    int columns;
    int rows;

    std::vector<Cell<T> *> grid = std::vector<Cell<T> *>();

    Grid(int width, int height, int cell_size = 100)
    {
        this->resize(width, height, cell_size);
    }

    // The grid owns its cells, so it can't be copied
    Grid(const Grid &) = delete;
    Grid &operator=(const Grid &) = delete;

    ~Grid()
    {
        this->delete_cells();
    }

    // Change the size. This also resets the grid
    void resize(int width, int height, int cell_size)
    {
        this->width = width;
        this->height = height;
        this->cell_size = std::max(cell_size, 1);
        this->columns = this->count_cells(width);
        this->rows = this->count_cells(height);
        this->reset();
    }

    // Reset the grid
    void reset()
    {
        this->delete_cells();

        for (int i = 0; i < this->columns * this->rows; i++)
        {
            this->grid.push_back(new Cell<T>(i));
        }
    }

    // Deprecate an object from the grid
    void deprecate(T *obj)
    {
        // Use the cell that the object was put in. It may have moved since then
        Cell<T> *cell = obj->get_grid_cell();

        if (cell != nullptr)
        {
            cell->remove(obj);
        }

        // Set the object's grid cell to null
        obj->set_grid_cell(nullptr);
    }

    // Get a cell from the grid
    Cell<T> *get(int x, int y)
    {
        if (x < 0 || y < 0 || x >= this->width || y >= this->height)
        {
            return nullptr;
        }

        return this->get_cell(x / this->cell_size, y / this->cell_size);
    }

    // Get the cell that an object belongs in. Objects that are off the grid belong in
    // the closest cell, so that they still collide with each other
    Cell<T> *get_nearest(T *obj)
    {
        int x = std::clamp(obj->current_position.x, 0.0f, this->width - 1.0f);
        int y = std::clamp(obj->current_position.y, 0.0f, this->height - 1.0f);

        return this->get(x, y);
    }

    // Put an object into the grid, or move it if it's already in there
    Cell<T> *put(T *obj)
    {
        Cell<T> *cell = this->get_nearest(obj);

        if (cell != obj->get_grid_cell())
        {
            this->deprecate(obj);
            cell->push_back(obj);
            obj->set_grid_cell(cell);
        }

        return cell;
    }

    // Fill the grid with objects
    void fill(std::vector<T *> objects)
    {
        for (T *obj : objects)
        {
            this->put(obj);
        }
    }

    // Call a function with a cell and each of the cells around it
    template <typename F>
    void for_each_neighbor(Cell<T> *cell, F function)
    {
        if (cell == nullptr)
        {
            return;
        }

        int column = cell->index % this->columns;
        int row = cell->index / this->columns;

        // Stay inside of the grid
        int first_row = std::max(row - 1, 0);
        int last_row = std::min(row + 1, this->rows - 1);
        int first_column = std::max(column - 1, 0);
        int last_column = std::min(column + 1, this->columns - 1);

        for (int y = first_row; y <= last_row; y++)
        {
            for (int x = first_column; x <= last_column; x++)
            {
                function(this->get_cell(x, y));
            }
        }
    }

    // Call a function with every pair of objects that might touch. Each pair comes up only
    // once, so this is faster than finding the collisions of every object
    template <typename F>
    void for_each_pair(F function)
    {
        for (int row = 0; row < this->rows; row++)
        {
            for (int column = 0; column < this->columns; column++)
            {
                Cell<T> *cell = this->get_cell(column, row);

                if (cell->objects.empty())
                {
                    continue;
                }

                // The other four neighbors do the pairs with this cell
                this->for_each_pair_inside(cell, function);
                this->for_each_pair_between(cell, column + 1, row, function);
                this->for_each_pair_between(cell, column - 1, row + 1, function);
                this->for_each_pair_between(cell, column, row + 1, function);
                this->for_each_pair_between(cell, column + 1, row + 1, function);
            }
        }
    }

    // Find all the collisions for each object in a cell
    void find_collisions(Cell<T> *current_cell)
    {
        auto check_cell = [this, current_cell](Cell<T> *other_cell)
        {
            this->check_collisions(current_cell, other_cell);
        };

        this->for_each_neighbor(current_cell, check_cell);
    }

    // Find all the collisions for a single object
    void find_collisions(T *obj)
    {
        auto collide = [this, obj](Cell<T> *cell)
        {
            this->collide_with_cell(obj, cell);
        };

        this->for_each_neighbor(obj->get_grid_cell(), collide);
        this->move_objects();
        this->put(obj);
    }

    // Update a cell, moving the objects that have left it
    void update_cell(Cell<T> *cell)
    {
        // Go backwards, since moving an object erases it from the cell
        for (int i = cell->size() - 1; i >= 0; i--)
        {
            this->put(cell->at(i));
        }
    }

    // Update the cell objects
    void update(Cell<T> *current_cell, Cell<T> *other_cell)
    {
        this->update_cell(current_cell);
        this->update_cell(other_cell);
    }

    // Check for collisions
    void check_collisions(Cell<T> *current_cell, Cell<T> *other_cell)
    {
        // Iterate over all the objects in the current cell and the other cell
        for (T *obj_1 : current_cell->objects)
        {
            for (T *obj_2 : other_cell->objects)
            {
                obj_1->handle_collision(obj_2);
            }
        }

        // Update the cells
        this->update(current_cell, other_cell);
    }

private:
    // The objects that have to change cells. Kept here to avoid allocating every time
    std::vector<T *> moved;

    // Get how many cells are needed to cover a length. This rounds up, so that the right
    // and bottom edges are covered too
    int count_cells(int length)
    {
        return std::max((length + this->cell_size - 1) / this->cell_size, 1);
    }

    Cell<T> *get_cell(int column, int row)
    {
        return this->grid[row * this->columns + column];
    }

    template <typename F>
    void for_each_pair_inside(Cell<T> *cell, F &function)
    {
        for (size_t i = 0; i < cell->objects.size(); i++)
        {
            for (size_t j = i + 1; j < cell->objects.size(); j++)
            {
                function(cell->objects[i], cell->objects[j]);
            }
        }
    }

    // The other cell doesn't have to be inside of the grid
    template <typename F>
    void for_each_pair_between(Cell<T> *cell, int other_column, int other_row, F &function)
    {
        if (other_column < 0 || other_column >= this->columns || other_row >= this->rows)
        {
            return;
        }

        for (T *other : this->get_cell(other_column, other_row)->objects)
        {
            for (T *obj : cell->objects)
            {
                function(obj, other);
            }
        }
    }

    // Collide an object with everything in a cell
    void collide_with_cell(T *obj, Cell<T> *cell)
    {
        for (T *other : cell->objects)
        {
            bool was_touching = obj->handle_collision(other);

            // Wait before moving the other object, since its cell is being iterated
            if (was_touching && this->get_nearest(other) != cell)
            {
                this->moved.push_back(other);
            }
        }
    }

    // Put every object that has left its cell into the right one
    void move_objects()
    {
        for (T *obj : this->moved)
        {
            this->put(obj);
        }

        this->moved.clear();
    }

    // Delete the cells. The objects belong to whoever made them, but they can't
    // keep pointing at a cell that is gone
    void delete_cells()
    {
        for (Cell<T> *cell : this->grid)
        {
            for (T *obj : cell->objects)
            {
                obj->set_grid_cell(nullptr);
            }

            delete cell;
        }

        this->grid.clear();
    }
};

#endif // VERLET_GRID_HPP
