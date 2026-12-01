#!/usr/bin/env python3
"""Research-only build-local P27 disable return-code containment."""
import hashlib
import pathlib
import sys

PIN = '0221c5496a4af08cc5af3ff6d33689ac17479216'
START = 'esp_err_t dac_continuous_disable('
END = '\nesp_err_t dac_continuous_start_async_writing('


def blob(raw):
    return hashlib.sha1(b'blob ' + str(len(raw)).encode() + b'\0' + raw).hexdigest()


def transform_body(body):
    edits = [
        ('    esp_intr_disable(handle->intr_handle);',
         '    esp_err_t first_error = esp_intr_disable(handle->intr_handle);'),
        ('            dac_priv_disable_channel(i);',
         '            esp_err_t err = dac_priv_disable_channel(i);\n'
         '            if (first_error == ESP_OK) { first_error = err; }'),
        ('    esp_pm_lock_release(handle->pm_lock);',
         '    esp_err_t pm_err = esp_pm_lock_release(handle->pm_lock);\n'
         '    if (first_error == ESP_OK) { first_error = pm_err; }'),
        ('    return ESP_OK;', '    return first_error;'),
    ]
    for old, new in edits:
        if body.count(old) != 1 or new in body:
            raise ValueError('unexpected disable body')
        body = body.replace(old, new, 1)
    return body


def transform(raw):
    if blob(raw) != PIN:
        raise ValueError('expected exact QA056 neutral-overlay SDK blob')
    source = raw.decode('utf-8')
    if source.count(START) != 1 or source.count(END) != 1:
        raise ValueError('unexpected disable boundaries')
    a = source.index(START)
    b = source.index(END, a)
    return (source[:a] + transform_body(source[a:b]) + source[b:]).encode()


def main():
    driver, output = map(pathlib.Path, sys.argv[1:])
    if driver.resolve() == output.resolve():
        raise ValueError('research output must be separate from input')
    changed = transform(driver.read_bytes())
    with output.open('xb') as f:
        f.write(changed)
    print('input', PIN, 'output', blob(changed))


if __name__ == '__main__':
    main()
