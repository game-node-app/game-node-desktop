import { describe, expect, it, vi } from 'vitest';
import { fireEvent, renderHook, waitFor } from '@testing-library/react';
import { useModalLayer } from './modalLayer';

describe('modalLayer', () => {
  it('renders the last opened layer on top and closes only it on Escape', async () => {
    const first = vi.fn();
    const second = vi.fn();
    const firstLayer = renderHook(() =>
      useModalLayer({ opened: true, closeOnEscape: true, onClose: first }),
    );
    const secondLayer = renderHook(() =>
      useModalLayer({ opened: true, closeOnEscape: true, onClose: second }),
    );

    await waitFor(() => {
      expect(secondLayer.result.current.zIndex).toBeGreaterThan(
        firstLayer.result.current.zIndex,
      );
    });

    fireEvent.keyDown(window, { key: 'Escape' });

    expect(first).not.toHaveBeenCalled();
    expect(second).toHaveBeenCalledTimes(1);
  });

  it('closes a higher-zIndex child layer on the first Escape while leaving the parent open', async () => {
    const parent = vi.fn();
    const child = vi.fn();
    const parentLayer = renderHook(() =>
      useModalLayer({ opened: true, closeOnEscape: true, onClose: parent, zIndex: 1000 }),
    );
    const childLayer = renderHook(() =>
      useModalLayer({ opened: true, closeOnEscape: true, onClose: child, zIndex: 1010 }),
    );

    await waitFor(() => {
      expect(childLayer.result.current.isTopmost).toBe(true);
      expect(parentLayer.result.current.isTopmost).toBe(false);
      expect(childLayer.result.current.zIndex).toBeGreaterThan(
        parentLayer.result.current.zIndex,
      );
    });

    fireEvent.keyDown(window, { key: 'Escape' });

    expect(child).toHaveBeenCalledTimes(1);
    expect(parent).not.toHaveBeenCalled();
  });
});
