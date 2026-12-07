#include "app/App.h"

int main(int argc, char** argv)
{
    App app;
    return app.run(argc > 1 ? argv[1] : "");
}
