import { test, expect } from "@playwright/test";

test("dashboard loads", async ({ page }) => {
  await page.goto("/");
  await expect(page.getByRole("heading", { name: /Activity Monitor/i })).toBeVisible();
});

test("theme toggle works", async ({ page }) => {
  await page.goto("/");
  await page.getByRole("button", { name: /Light|Dark/i }).click();
  const theme = await page.evaluate(() => document.documentElement.dataset.theme);
  expect(theme).toBeTruthy();
});
