/*
 * Hydra driver -- generic platform service driver support.
 *
 * Copyright (c) 2011-2015 Qualcomm Technologies International, Ltd.
 *
 * All Rights Reserved.
 *
 */
#include <hydra/hif.h>
#include <hydra/service.h>
#include <hydra/service_driver.h>
#include <hydra/generic.h>

struct hydra_driver {
	struct os_list_node         node;
	struct hydra_service_driver *service_driver;
};

#define node_to_service_driver(node) (((struct hydra_driver *)(node))->service_driver)

static struct os_list drivers;

/**
 * Initialize the generic service driver sub-module.
 *
 * Platforms using the generic service driver support must call this
 * before registering any service drivers or adding any HIFs.
 *
 * @return 0 on success; -ve error code otherwise.
 */
int hydra_generic_driver_module_setup(void)
{
	os_list_init(&drivers);
	return 0;
}

/**
 * Clean-up the generic service driver sub-module.
 *
 * @return 0 on success; -ve error code otherwise.
 */
void hydra_generic_driver_module_shutdown(void)
{
}

static bool try_entry(struct hydra_service_driver *driver, struct hydra_service *service)
{
	if (service->driver == NULL && service->available && driver->class == service->class) {
		service->driver = driver;
		driver->entry(service);
		return true;
	}
	return false;
}

static void try_exit(struct hydra_service_driver *driver, struct hydra_service *service)
{
	if (service->driver && service->driver == driver) {
		driver->exit(service);
		service->driver = NULL;
	}
}

static void try_entry_helper(struct os_list_node *node, void *arg)
{
	struct hydra_service        *service = (struct hydra_service *)node;
	struct hydra_service_driver *driver = arg;

	try_entry(driver, service);
}

static void try_exit_helper(struct os_list_node *node, void *arg)
{
	struct hydra_service        *service = (struct hydra_service *)node;
	struct hydra_service_driver *driver = arg;

	try_exit(driver, service);
}

int hydra_service_driver_register(struct hydra_service_driver *driver)
{
	struct hydra_driver *drv;

	drv = os_alloc(sizeof(*drv));
	if (drv == NULL)
		return -ENOMEM;
	drv->service_driver = driver;
	driver->priv = drv;

	os_mutex_lock(&hydra_services_mutex);

	os_list_add_tail(&drivers, &drv->node);
	__hydra_service_for_each(try_entry_helper, driver);

	os_mutex_unlock(&hydra_services_mutex);
	return 0;
}

void hydra_service_driver_unregister(struct hydra_service_driver *driver)
{
	struct hydra_driver *drv = driver->priv;

	os_mutex_lock(&hydra_services_mutex);

	__hydra_service_for_each(&try_exit_helper, driver);
	os_list_del(&drv->node);

	os_mutex_unlock(&hydra_services_mutex);

	os_free(drv);
	driver->priv = NULL;
}

int hydra_hif_create_child(struct hydra_hif *hif, struct hydra_service *service, bool is_hif)
{
	struct os_list_node *node;

	for (node = os_list_head(&drivers); node != os_list_end(&drivers); node = node->next) {
		struct hydra_service_driver *driver = node_to_service_driver(node);
		if (try_entry(driver, service))
			break;
	}
	return 0;
}

void hydra_hif_destroy_child(struct hydra_hif *hif, struct hydra_service *service, bool is_hif)
{
	struct hydra_service_driver *driver = service->driver;

	try_exit(driver, service);
}
