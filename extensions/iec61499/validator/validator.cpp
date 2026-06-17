#include "validator.h"

ValidationResult Validator::validate(const DeviceModel &model)
{
    const DefaultModelValidator validator;
    return validator.validate(model);
}

ValidationResult Validator::validate(const FBNetwork &network)
{
    const DefaultModelValidator validator;
    return validator.validate(network);
}
