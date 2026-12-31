#ifndef OBJECT_LIMITER_HPP
#define OBJECT_LIMITER_HPP

#include <vector>
#include <objects/verlet/grid.hpp>

class ObjectLimiter
{
public:
    int max_objects;

    ObjectLimiter(int max_objects)
    {
        this->max_objects = max_objects;
    }

    // Set the max objects
    void set_max_objects(int max_objects)
    {
        this->max_objects = max_objects;
    }

    // Check if the object is within the limit
    bool within_limit(int current_objects)
    {
        return current_objects < this->max_objects;
    }

    // Pop the oldest object from the array if over limit. The popped object is
    // deleted, so the objects have to be made with new
    template <typename T>
    void update(std::vector<T *> *objects, Grid<T> *grid = nullptr)
    {
        if ((int)objects->size() > this->max_objects)
        {
            T *oldest = objects->at(0);

            if (grid != nullptr)
            {
                grid->deprecate(oldest);
            }

            objects->erase(objects->begin());
            delete oldest;
        }
    }
};

#endif // OBJECT_LIMITER_HPP
