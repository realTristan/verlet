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
        this->width = width;
        this->height = height;
        this->cell_size = std::max(cell_size, 1);

        // Round up so that the right and bottom edges are covered too
        this->columns = std::max((width + this->cell_size - 1) / this->cell_size, 1);
        this->rows = std::max((height + this->cell_size - 1) / this->cell_size, 1);
        this->reset();
    }

    // The grid owns its cells, so it can't be copied
    Grid(const Grid &) = delete;
    Grid &operator=(const Grid &) = delete;

    ~Grid()
    {
        this->delete_cells();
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
            for (int i = 0; i < cell->size(); i++)
            {
                if (cell->at(i) == obj)
                {
                    cell->erase(i);
                    break;
                }
            }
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

        return this->grid[(y / this->cell_size) * this->columns + x / this->cell_size];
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

        int x = cell->index % this->columns;
        int y = cell->index / this->columns;

        for (int row = std::max(y - 1, 0); row <= std::min(y + 1, this->rows - 1); row++)
        {
            for (int column = std::max(x - 1, 0); column <= std::min(x + 1, this->columns - 1); column++)
            {
                function(this->grid[row * this->columns + column]);
            }
        }
    }

    // Find all the collisions for each object in a cell
    void find_collisions(Cell<T> *current_cell)
    {
        this->for_each_neighbor(current_cell,
                                [this, current_cell](Cell<T> *other_cell)
        {
            this->check_collisions(current_cell, other_cell);
        });
    }

    // Find all the collisions for a single object
    void find_collisions(T *obj)
    {
        this->moved.clear();
        this->for_each_neighbor(obj->get_grid_cell(),
                                [this, obj](Cell<T> *other_cell)
        {
            for (T *other : other_cell->objects)
            {
                // Wait before moving the other object, since its cell is being
                // iterated
                if (obj->handle_collision(other) && this->get_nearest(other) != other_cell)
                {
                    this->moved.push_back(other);
                }
            }
        });

        // Update the cells
        for (T *other : this->moved)
        {
            this->put(other);
        }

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
