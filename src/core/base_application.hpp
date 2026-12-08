#pragma once


namespace core {

  class BaseApplication {
  public:
    virtual ~BaseApplication() = default;

    virtual int Run() = 0;
  };

}
