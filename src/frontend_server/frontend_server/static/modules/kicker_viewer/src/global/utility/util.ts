
/**
 * @param value Object which is undefined or of Partial type
 * @param defaultValue Object which is used as fallback if the first object is missing an attribute of this default
 * @returns the first argument but supplemented with attributes of the second attribute if they were undefined
 */
export function supplement<T>(value: Partial<T> | undefined, defaultValue: T) : T {
    if (value === undefined) return defaultValue

    const result = {} as T

    for (const key in defaultValue) {
        if (typeof value[key] === 'object' && !(value[key] instanceof Array)) {
            result[key] = supplement(value[key], defaultValue[key])
        } else {
            result[key] = value[key] ?? defaultValue[key]
        }
    }
    return result
}