import pytest
import uuid

BASE = "/api/v1"

async def register_and_get_token(service_client, email=None, password="testpass"):
    if email is None:
        email = f"test_{uuid.uuid4().hex}@example.com"

    # Регистрация
    register_resp = await service_client.post(
        f"{BASE}/auth/register",
        json={"email": email, "password": password}
    )

    assert register_resp.status == 200, f"Register failed: {register_resp.text}"
    data = register_resp.json()

    token = data["token"]
    user_id = data["user"]["id"]
    return token, user_id

@pytest.mark.asyncio
async def test_sites_crud(service_client):
    token, _ = await register_and_get_token(service_client)
    headers = {"Authorization": f"Bearer {token}"}

    # создаем сайт
    create_resp = await service_client.post(
        f"{BASE}/sites",
        json={
            "url": "https://example.com",
            "name": "Example",
            "check_interval_seconds": 60,
            "is_active": True,
            "description": "Test site"
        },
        headers=headers
    )
    assert create_resp.status == 201
    site = create_resp.json()
    site_id = site["id"]

    # список сайтов
    list_resp = await service_client.get(f"{BASE}/sites", headers=headers)
    assert list_resp.status == 200
    sites = list_resp.json()
    assert any(s["id"] == site_id for s in sites["sites"])

    # получить сайт по id
    get_resp = await service_client.get(f"{BASE}/sites/{site_id}", headers=headers)
    assert get_resp.status == 200
    s = get_resp.json()
    assert s["id"] == site_id

    # обновление сайта
    update_resp = await service_client.put(
        f"{BASE}/sites/{site_id}",
        json={
            "url": "https://example.org",
            "name": "ExampleOrg",
            "check_interval_seconds": 120,
            "is_active": True,
            "description": "Updated"
        },
        headers=headers
    )
    assert update_resp.status == 200
    updated = update_resp.json()
    assert updated["check_interval_seconds"] == 120

    # история проверок
    history_resp = await service_client.get(f"{BASE}/sites/{site_id}/history", headers=headers)
    assert history_resp.status == 200
    history_data = history_resp.json()
    assert "site_id" in history_data

    # сводка сайта
    summary_resp = await service_client.get(f"{BASE}/sites/{site_id}/summary", headers=headers)
    assert summary_resp.status == 200
    summary_data = summary_resp.json()
    assert summary_data["id"] == site_id

    # удаление сайта
    delete_resp = await service_client.delete(f"{BASE}/sites/{site_id}", headers=headers)
    assert delete_resp.status == 204

    # проверка что сайт удален
    list_resp2 = await service_client.get(f"{BASE}/sites", headers=headers)
    assert list_resp2.status == 200
    sites2 = list_resp2.json()
    assert all(s["id"] != site_id for s in sites2["sites"])

@pytest.mark.asyncio
async def test_users_crud(service_client):
    token, _ = await register_and_get_token(service_client)
    headers = {"Authorization": f"Bearer {token}"}

    # получить всех пользователей
    get_resp = await service_client.get(f"{BASE}/users", headers=headers)
    assert get_resp.status in [200, 403]
    if get_resp.status == 200:
        users = get_resp.json()
        assert isinstance(users, list)

    # создаем нового пользователя с уникальным email
    new_email = f"user_{uuid.uuid4().hex}@example.com"
    create_resp = await service_client.post(
        f"{BASE}/users",
        json={
            "name": "New User",
            "email": new_email,
            "password": "newpass123",
            "is_active": True,
            "roles": ["User"]
        },
        headers=headers
    )
    assert create_resp.status in [200, 403]
    if create_resp.status == 200:
        user = create_resp.json()
        user_id = user["id"]
        assert user["email"] == new_email

        # обновление пользователя
        patch_resp = await service_client.patch(
            f"{BASE}/users/{user_id}",
            json={"name": "Updated User"},
            headers=headers
        )
        assert patch_resp.status == 200
        updated_user = patch_resp.json()
        assert updated_user["name"] == "Updated User"

        # удаление пользователя
        delete_resp = await service_client.delete(f"{BASE}/users/{user_id}", headers=headers)
        assert delete_resp.status == 204
